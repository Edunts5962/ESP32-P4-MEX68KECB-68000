#include "P4_Display.h"
#include "P4_Board.h"
#include "Rotation.h"
#include "FrameCache31.h"
#include "DirtyTiles12.h"
#include "soc/soc_caps.h"
#include "esp_lcd_mipi_dsi.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_ldo_regulator.h"
#include "esp_heap_caps.h"
#include "esp_err.h"
#include "esp_cache.h"
#include "esp_private/esp_cache_private.h"
#include "driver/ppa.h"
#include "freertos/semphr.h"
#include "src/lcd/esp_lcd_st7701.h"
#include <cstring>
#ifdef ARDUINO_ARCH_ESP32
#include "sdkconfig.h"
#endif
namespace Display {
    static esp_lcd_panel_handle_t panel = nullptr;
    static esp_lcd_panel_io_handle_t io = nullptr;
    static esp_lcd_dsi_bus_handle_t bus = nullptr;
    static esp_ldo_channel_handle_t ldo = nullptr;
    static SemaphoreHandle_t copied = nullptr;
    static ppa_client_handle_t ppa = nullptr;
    static uint16_t *logical = nullptr, *native = nullptr;
    static uint16_t *previous = nullptr;
    static uint16_t *frames[2] = {
        nullptr, nullptr
    };
    static bool doubleBuffer = false;
    static unsigned front = 0;
    static DirtyTiles12::Mask stale[2];
    static uint32_t partialCount = 0, rotatedPixels = 0, deferred = 0;
    static bool firstSubmitted = false, illuminated = false;
    uint32_t partialFrames(){
        return partialCount;
    }
    uint32_t lastRotatedPixels(){
        return rotatedPixels;
    }
    uint32_t deferredPolls(){
        return deferred;
    }
    static bool switchPending = false;
    static uint32_t switchBaseline = 0, switchAt = 0;
    static uint32_t ppaFrames = 0, cpuFrames = 0, syncFailures = 0;
    bool doubleBuffered(){
        return doubleBuffer;
    }
    uint32_t acceleratedFrames(){
        return ppaFrames;
    }
    uint32_t softwareFrames(){
        return cpuFrames;
    }
    uint32_t synchronizationFailures(){
        return syncFailures;
    }
    static bool previousValid=false;
    static uint32_t skipped=0;
    static uint32_t scanCount=0;
    static const char* scanSource="NONE";
    static bool IRAM_ATTR scanDone(esp_lcd_panel_handle_t,esp_lcd_dpi_panel_event_data_t*,void*) {
        __atomic_add_fetch(&scanCount,1u,__ATOMIC_RELAXED);
        return false;
    }
    // Prefer framebuffer completion; older IDF exposes on_refresh_done.
    // Two fresh completion events are retained as a conservative recycle guard.
    template<class C> static auto attachScan(C& c,int) -> decltype(c.on_frame_buf_complete=scanDone,void()) {
        c.on_frame_buf_complete=scanDone;
        scanSource="FB_COMPLETE";
    }
    template<class C> static void attachScan(C& c,long) {
        c.on_refresh_done=scanDone;
        scanSource="REFRESH_DONE";
    }
    uint32_t scanEvents(){
        return __atomic_load_n(&scanCount,__ATOMIC_RELAXED);
    }
    const char* scanEventSource(){
        return scanSource;
    }
    static size_t allocBytes = 0, alignment = 0;
    static bool active = false, verifiedPpa = false, pwm = false;
    static int light = 100;
    static bool pwmUnavailable = false;
    static const char* fault = "NONE";
    static uint32_t ppaErrors = 0, lightErrors = 0, dmaDone = 0;
    const char* faultReason() {
        return fault;
    }
    uint32_t ppaFailures() {
        return ppaErrors;
    }
    uint32_t backlightFailures() {
        return lightErrors;
    }
    uint32_t dmaCompletions() {
        return __atomic_load_n(&dmaDone, __ATOMIC_RELAXED);
    }

    // Stop presenting after an uncertain transfer. Do not retry or reuse its buffer.
    // A dark panel is intentional on fatal error, not a processor reset.
    static void stopDisplay(const char* reason) {
        if (!active) return;
        fault = reason;
        ++syncFailures;
        active = false;
        previousValid = false;
        if (pwm) {
            ledcDetach(Board::Backlight);
            pwm = false;
        }
        pinMode(Board::Backlight, OUTPUT);
        digitalWrite(Board::Backlight, LOW);
        illuminated = false;
        Serial.printf("[GFX131] FATAL reason=%s ms=%lu dma_done=%lu; backlight OFF; reset required\n",
        fault, (unsigned long)millis(), (unsigned long)dmaCompletions());
    }

    static bool check(esp_err_t e, const char *what) {
        Serial.printf("[LCD] %s: %s\n", what, esp_err_to_name(e));
        return e == ESP_OK;
    }

    static bool IRAM_ATTR transferDone(esp_lcd_panel_handle_t, esp_lcd_dpi_panel_event_data_t *, void *context) {
        __atomic_add_fetch(&dmaDone, 1u, __ATOMIC_RELAXED);
        BaseType_t wake = pdFALSE;
        xSemaphoreGiveFromISR(static_cast<SemaphoreHandle_t>(context), &wake);
        return wake == pdTRUE;
    }

    bool begin() {
        // Report the actual SDK header configuration, not a sketch-local override.
#if defined(CONFIG_LCD_DSI_ISR_CACHE_SAFE) && CONFIG_LCD_DSI_ISR_CACHE_SAFE
        const unsigned cacheSafe29 = 1;
#else
        const unsigned cacheSafe29 = 0;
#endif
#if defined(CONFIG_DW_GDMA_ISR_IRAM_SAFE) && CONFIG_DW_GDMA_ISR_IRAM_SAFE
        const unsigned dmaSafe29 = 1;
#else
        const unsigned dmaSafe29 = 0;
#endif
        Serial.printf("[LCD29] dsi_cache_safe=%u dw_gdma_iram_safe=%u; SDK headers\n", cacheSafe29, dmaSafe29);
        fault = "INIT_INCOMPLETE";
        pinMode(Board::Backlight, OUTPUT);
        digitalWrite(Board::Backlight, LOW);
        const uint32_t caps = MALLOC_CAP_SPIRAM | MALLOC_CAP_DMA;
        if (!check(esp_cache_get_alignment(caps, &alignment), "cache alignment") || !alignment) return false;
        allocBytes = ((Board::Bytes + alignment - 1) / alignment) * alignment;
        logical = static_cast<uint16_t *>(heap_caps_aligned_alloc(alignment, allocBytes, caps));
        native = static_cast<uint16_t *>(heap_caps_aligned_alloc(alignment, allocBytes, caps));
        copied = xSemaphoreCreateBinary();
        if (!logical || !native || !copied) {
            Serial.println("[LCD] FAIL: framebuffer or semaphore allocation");
            return false;
        }
        previous = static_cast<uint16_t *>(heap_caps_aligned_alloc(alignment, allocBytes, caps));// optional 750 KiB
        Serial.printf("[LCD43] frame_bytes=%lu alignment=%lu dedup_cache=%u\n",
        (unsigned long)allocBytes,(unsigned long)alignment,unsigned(previous!=nullptr));
        memset(logical, 0, allocBytes);
        memset(native, 0, allocBytes);
        esp_ldo_channel_config_t power = {
        };
        power.chan_id = Board::DsiLdo;
        power.voltage_mv = Board::DsiMv;
        if (!check(esp_ldo_acquire_channel(&power, &ldo), "PHY LDO 2.5 V")) return false;
        esp_lcd_dsi_bus_config_t bc = ST7701_PANEL_BUS_DSI_2CH_CONFIG();
        if (!check(esp_lcd_new_dsi_bus(&bc, &bus), "DSI bus")) return false;
        esp_lcd_dbi_io_config_t dc = ST7701_PANEL_IO_DBI_CONFIG();
        if (!check(esp_lcd_new_panel_io_dbi(bus, &dc, &io), "DBI control")) return false;
        esp_lcd_dpi_panel_config_t dpi = ST7701_480_360_PANEL_60HZ_DPI_CONFIG(LCD_COLOR_PIXEL_FORMAT_RGB565);
        dpi.num_fbs = P4_ENABLE_DOUBLE_FB ? 2 : 1;// Two driver-owned scanout buffers; no copy in the qualified path.
        st7701_vendor_config_t vendor = {
        };
        vendor.mipi_config.dsi_bus = bus;
        vendor.mipi_config.dpi_config = &dpi;
        vendor.flags.use_mipi_interface = 1;
        esp_lcd_panel_dev_config_t pc = {
        };
        pc.reset_gpio_num = Board::LcdReset;
        pc.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
        pc.bits_per_pixel = 16;
        pc.vendor_config = &vendor;
        if (!check(esp_lcd_new_panel_st7701(io, &pc, &panel), "ST7701 creation")) return false;
        if (!check(esp_lcd_panel_reset(panel), "reset")) return false;
        if (!check(esp_lcd_panel_init(panel), "init")) return false;
        esp_lcd_dpi_panel_event_callbacks_t callbacks = {
        };
        callbacks.on_color_trans_done = transferDone;
        // Copy profile needs only DMA completion, as in Southern Cross .
        if (P4_ENABLE_DOUBLE_FB) attachScan(callbacks,0);
        if (!check(esp_lcd_dpi_panel_register_event_callbacks(panel, &callbacks, copied), "DMA callback")) return false;
#if P4_ENABLE_PPA
        ppa_client_config_t config = {
        };
        config.oper_type = PPA_OPERATION_SRM;
        if (!check(ppa_register_client(&config, &ppa), "PPA client")) ppa = nullptr;
#endif
        void *first = nullptr, *second = nullptr;
        if (P4_ENABLE_DOUBLE_FB && esp_lcd_dpi_panel_get_frame_buffer(panel, 2, &first, &second) == ESP_OK && first && second && first != second &&
        uintptr_t(first) % alignment == 0 && uintptr_t(second) % alignment == 0 && allocBytes == Board::Bytes) {
            frames[0] = static_cast<uint16_t*>(first);
            frames[1] = static_cast<uint16_t*>(second);
            doubleBuffer = true;
        }
        Serial.printf("[GFX91] double=%u scan=%s\n",unsigned(doubleBuffer),scanSource);
        stale[0].all();
        stale[1].all();
        active = true;
        fault = "NONE";
        return true;
    }
    uint16_t *canvas() {
        return logical;
    }
    bool ready() {
        return active;
    }
    int brightness() {
        return pwmUnavailable ? 100 : light;
    }
    bool setBrightness(int percent) {
        if (!active) return false;
        percent = percent < 20 ? 20 : percent > 100 ? 100 : percent;
        light = percent;
        // Keep the panel dark until first copy completes (or scan events in double mode).
        if (!illuminated) return true;
        if (pwmUnavailable) return false;
        if (!pwm) {
            if (!ledcAttach(Board::Backlight, 5000, 8)) {
                pinMode(Board::Backlight, OUTPUT);
                digitalWrite(Board::Backlight,HIGH);
                pwmUnavailable = true;
                ++lightErrors;
                Serial.println("[GFX131] PWM attach failed; fixed full brightness until reset");
                return false;
            }
            pwm = true;
        }
        if (!ledcWrite(Board::Backlight, percent * 255 / 100)) {
            ++lightErrors;
            ledcDetach(Board::Backlight);
            pwm = false;
            pwmUnavailable = true;
            pinMode(Board::Backlight, OUTPUT);
            digitalWrite(Board::Backlight, HIGH);
            Serial.println("[GFX131] PWM write failed; fixed full brightness until reset");
            return false;
        }
        light = percent;
        return true;
    }
    bool ppaAvailable() {
        return verifiedPpa;
    }

    static esp_err_t rotatePpa(uint16_t* target) {
        esp_err_t sync = esp_cache_msync(logical, allocBytes, ESP_CACHE_MSYNC_FLAG_DIR_C2M);
        if (sync != ESP_OK) return sync;
        sync = esp_cache_msync(target, allocBytes, ESP_CACHE_MSYNC_FLAG_DIR_C2M);
        if (sync != ESP_OK) return sync;
        ppa_srm_oper_config_t c = {
        };
        c.in.buffer = logical;
        c.in.pic_w = c.in.block_w = Board::W;
        c.in.pic_h = c.in.block_h = Board::H;
        c.in.srm_cm = PPA_SRM_COLOR_MODE_RGB565;
        c.out.buffer = target;
        c.out.buffer_size = allocBytes;
        c.out.pic_w = Board::NativeW;
        c.out.pic_h = Board::NativeH;
        c.out.srm_cm = PPA_SRM_COLOR_MODE_RGB565;
        // Same clockwise convention as the manufacturer's 90-degree rotation.
        c.rotation_angle = PPA_SRM_ROTATION_ANGLE_270;
        c.scale_x = c.scale_y = 1.0f;
        c.mode = PPA_TRANS_MODE_BLOCKING;
        esp_err_t e = ppa_do_scale_rotate_mirror(ppa, &c);
        if (e != ESP_OK) return e;
        return esp_cache_msync(target, allocBytes, ESP_CACHE_MSYNC_FLAG_DIR_M2C);
    }

    bool qualifyPpa(uint32_t &sw, uint32_t &hw) {
        previousValid=false;
        stale[0].all();
        stale[1].all();
        verifiedPpa=false;
        sw = hw = 0;
        if (!active) return false;
        for (unsigned y = 0; y < Board::H; ++y) {
            for (unsigned x = 0; x < Board::W; ++x) {
                logical[y * Board::W + x] = static_cast<uint16_t>((x * 173u) ^ (y * 313u) ^ (x * y));
            }
        }
        uint32_t t = micros();
        rotateCW(logical, native, Board::W, Board::H);
        sw = micros() - t;
        if (!ppa) return false;
        // Ensure an operation that writes nothing cannot pass the comparison.
        memset(native, 0, allocBytes);
        t = micros();
        esp_err_t e = rotatePpa(native);
        hw = micros() - t;
        if (!check(e, "PPA full-frame rotation")) return false;
        unsigned errors = 0;
        for (unsigned y = 0; y < Board::H; ++y) {
            for (unsigned x = 0; x < Board::W; ++x) {
                if (native[x * Board::H + (Board::H - 1 - y)] != logical[y * Board::W + x]) ++errors;
            }
        }
        Serial.printf("[PPA] mismatches=%u/%u\n", errors, Board::Pixels);
        verifiedPpa = errors == 0;
        return verifiedPpa;
    }

    uint32_t skippedFrames(){
        return skipped;
    }

    static void lightAfterFirstFrame() {
        if (!illuminated && firstSubmitted) {
            illuminated = true;
            setBrightness(light);
        }
    }

    bool service() {
        if (!active) return false;
        if (doubleBuffer && switchPending) {
            if (uint32_t(scanEvents() - switchBaseline) < 2u) {
                if (uint32_t(millis() - switchAt) >= 120u) {
                    Serial.println("[GFX12] scan timeout; display frozen safely until reset");
                    stopDisplay("SCAN_TIMEOUT");
                }
                else {
                    ++deferred;
                }
                return false;
            }
            switchPending = false;
            lightAfterFirstFrame();
        }
        return true;
    }

    bool present(bool usePpa, uint32_t &rotationUs, uint32_t &transferUs, bool deduplicate) {
        rotationUs = transferUs = 0;
        if (!active || !service()) return false;
        if (FrameCache31::identical(previous, previousValid, logical, Board::Bytes, deduplicate)) {
            ++skipped;
            return false;
        }
        const unsigned back = doubleBuffer ? front ^ 1u : 0u;
        uint16_t* target = doubleBuffer ? frames[back] : native;
        const uint32_t tRot = micros();
        const bool comparable = previousValid && previous && deduplicate;
        DirtyTiles12::Mask changed;
        if (comparable && P4_ENABLE_PARTIAL_ROTATION && doubleBuffer) {
            changed = DirtyTiles12::difference(previous, logical);
            stale[0].merge(changed);
            stale[1].merge(changed);
        }
        else {
            changed.all();
            stale[0].all();
            stale[1].all();
        }
        const unsigned tiles = stale[back].count();
        // The full-frame PPA is retained for large changes. Small updates use the
        // CPU only on stale tiles; no writes to the buffer still being scanned.
        const bool partial = P4_ENABLE_PARTIAL_ROTATION && doubleBuffer && comparable &&
        tiles <= DirtyTiles12::Count / 5u;
        bool accelerated = !partial && usePpa && verifiedPpa;
        if (accelerated) {
            const esp_err_t result = rotatePpa(target);
            if (result != ESP_OK) {
                ++ppaErrors;
                verifiedPpa = false;
                accelerated = false;
                Serial.println("[GFX91] PPA runtime failure; CPU fallback");
                Serial.printf("[GFX131] PPA runtime error=%d ms=%lu; CPU latched\n",
                int(result), (unsigned long)millis());
            }
        }
        if (!accelerated) {
            if (partial) DirtyTiles12::rotate(stale[back], logical, target);
            else rotateCW(logical, target, Board::W, Board::H);
            if (esp_cache_msync(target, allocBytes, ESP_CACHE_MSYNC_FLAG_DIR_C2M) != ESP_OK) {
                Serial.println("[GFX13] cache synchronization failed; LCD stopped");
                stopDisplay("CACHE_SYNC");
                return false;
            }
        }
        rotationUs = micros() - tRot;
        xSemaphoreTake(copied, 0);
        const uint32_t tTx = micros();
        esp_err_t e = esp_lcd_panel_draw_bitmap(panel, 0, 0, Board::NativeW, Board::NativeH, target);
        bool completed = false;
        if (e == ESP_OK && doubleBuffer) {
            switchBaseline = scanEvents();
            switchAt = millis();
            switchPending = true;
            front = back;
            completed = true;
        }
        else if (e == ESP_OK) {
            completed = xSemaphoreTake(copied, pdMS_TO_TICKS(1000)) == pdTRUE;
        }
        transferUs = micros() - tTx;
        if (!completed) {
            Serial.printf("[GFX91] display stopped: draw=%s double=%u wait_us=%lu\n", esp_err_to_name(e), unsigned(doubleBuffer), (unsigned long)transferUs);
            stopDisplay(e == ESP_OK ? "DMA_TIMEOUT" : "DRAW_ERROR");
            return false;
        }
        stale[back].clear();
        if (accelerated) ++ppaFrames;
        else ++cpuFrames;
        if (partial) ++partialCount;
        rotatedPixels = partial ? tiles * DirtyTiles12::TW * DirtyTiles12::TH : Board::Pixels;
        if (comparable && P4_ENABLE_PARTIAL_ROTATION && doubleBuffer) {
            DirtyTiles12::remember(changed, previous, logical);
        }
        else {
            previousValid = FrameCache31::remember(previous, logical, Board::Bytes, deduplicate);
        }
        firstSubmitted = true;
        if (!doubleBuffer) lightAfterFirstFrame();
        return true;
    }
}
