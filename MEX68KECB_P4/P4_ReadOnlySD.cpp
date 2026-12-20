// Adapted from Southern Cross P4 P4_SafeSD.cpp (MIT). scoped explicit writes; no format.
#include "P4_ReadOnlySD.h"
#include "P4_Board.h"
#include "FileBrowser7.h"
#include "FileOps143.h"
#include "Cassette46.h"
#include "CapturePolicy59.h"
#include "driver/sdmmc_host.h"
#include "sdmmc_cmd.h"
#include "sd_pwr_ctrl_by_on_chip_ldo.h"
#include "diskio_impl.h"
#include "esp_heap_caps.h"
#include <cstring>
#include <cstdio>
#include <algorithm>
namespace SafeSD {
    bool mounted=false;
    uint64_t capacity=0;
    uint32_t rejected=0;
    char message[96]="SD not mounted";
    // Shared host: SD uses dedicated slot 0. Keep slot/power for this boot;
    // do not reset or deinitialize the shared controller while Hosted is alive.
    static bool wifiStarted=false, slotClaimed=false, slotFault=false, slotReady=false;
    static constexpr int StorageSlot=SDMMC_HOST_SLOT_0;
    static constexpr int HostedSlot=SDMMC_HOST_SLOT_1;

    static uint8_t* dmaRead=nullptr;
    static unsigned dmaSectors=0;
    static sdmmc_card_t card;
    static FATFS fs;
    static BYTE drive=0xff;
    static char prefix[4];
    static sd_pwr_ctrl_handle_t power=nullptr;
    static bool cardUp=false;
    bool networkLocked(){
        return wifiStarted && !slotClaimed && sdmmc_host_get_slot_width(StorageSlot)!=0;
    }
    bool lockForNetwork(){
        return wifiStarted || !slotClaimed;
    }// first radio init before SD, as in Espressif example
    void networkStarted(){
        wifiStarted=true;
    }

    static bool writing=false;// single application loop; enabled only within explicit scoped SD operations
    // after an uncertain capture write, never issue another physical
    // write in this boot. A FAT detach/remount discards the dirty in-memory window;
    // it does NOT repair disk metadata or retry the failed write.
    static bool captureWriteLocked=false,captureRecoverPending=false;
    bool captureWriteLocked59(){
        return captureWriteLocked;
    }
    static void captureQuarantine59(){
        if(!captureWriteLocked)Serial.println("[CAP59R4] SD write quarantine until reboot; read-only recovery requested");
        captureWriteLocked=true;
        captureRecoverPending=true;
    }
    static void captureRecover59();
    static constexpr unsigned StorageFreqKHz59=10000;
    static constexpr unsigned CaptureWriteSectors59=1;
    // trace only explicit capture operations; retry reads, never writes.
    static unsigned captureIoDepth59=0;
    static unsigned captureReadFaults59=0, captureWriteFaults59=0, captureDenied59=0;
    struct CaptureIo59 {
        explicit CaptureIo59(const char* operation,const char* path=nullptr) {
            if(captureIoDepth59++==0){
                captureReadFaults59=0;
                captureWriteFaults59=0;
                captureDenied59=0;
            }
            Serial.printf("[CAP59R4] begin %s path=%s mounted=%u drive=%u gate=%u dmaSectors=%u\n",operation,path?path:"-",unsigned(mounted),unsigned(drive),unsigned(writing),dmaSectors);
        }
        ~CaptureIo59(){
            if(--captureIoDepth59==0&&captureRecoverPending)captureRecover59();
        }
    };
    static DSTATUS status(BYTE p){
        return p==drive&&cardUp?(writing&&!captureWriteLocked?0:STA_PROTECT):STA_NOINIT;
    }
    static DRESULT read(BYTE p,BYTE *b,uint32_t sector,unsigned n){
        if(p!=drive||!cardUp||!n||uint64_t(sector)+n>card.csd.capacity||!b||!dmaRead||!dmaSectors||card.csd.sector_size!=512){
            if(captureIoDepth59){
                ++captureReadFaults59;
                Serial.printf("[CAP59R4][SD] invalid read drive=%u expected=%u sector=%lu count=%u cardUp=%u dma=%u sectorSize=%u\n",unsigned(p),unsigned(drive),(unsigned long)sector,n,unsigned(cardUp),dmaSectors,unsigned(card.csd.sector_size));
            }
            return RES_PARERR;
        }
        while(n){
            unsigned chunk=std::min(n,dmaSectors);
            esp_err_t e=sdmmc_read_sectors(&card,dmaRead,sector,chunk);
            if(e!=ESP_OK){
                Serial.printf("[SD READ] sector=%lu err=%s\n",(unsigned long)sector,esp_err_to_name(e));
                if(!captureIoDepth59)return RES_ERROR;
                ++captureReadFaults59;
                Serial.printf("[CAP59R4][SD] read failed sector=%lu count=%u esp=%d (%s) gate=%u; retry single sector\n",(unsigned long)sector,chunk,int(e),esp_err_to_name(e),unsigned(writing));
                // Retry the same sector using a smaller transfer; maximum two additional attempts.
                chunk=1;
                for(unsigned attempt=1;attempt<=2;++attempt){
                    e=sdmmc_read_sectors(&card,dmaRead,sector,chunk);
                    Serial.printf("[CAP59R4][SD] retry=%u sector=%lu esp=%d (%s)\n",attempt,(unsigned long)sector,int(e),esp_err_to_name(e));
                    if(e==ESP_OK)break;
                    ++captureReadFaults59;
                }
                if(e!=ESP_OK)return RES_ERROR;
            }
            memcpy(b,dmaRead,chunk*512);
            b+=chunk*512;
            sector+=chunk;
            n-=chunk;
        }
        return RES_OK;
    }
    // FAT metadata and file sectors may be written only inside the explicit save scope.
    static DRESULT writeSectors(BYTE p,const BYTE* b,uint32_t sector,unsigned n){
        if(!writing||captureWriteLocked){
            ++rejected;
            if(captureIoDepth59){
                ++captureDenied59;
                Serial.printf("[CAP59R4][SD] write denied: gate=%u quarantine=%u sector=%lu count=%u\n",unsigned(writing),unsigned(captureWriteLocked),(unsigned long)sector,n);
                // A read unexpectedly requiring writeback means a stale dirty FAT window.
                if(!writing&&!captureWriteLocked)captureQuarantine59();
            }
            return RES_WRPRT;
        }
        if(p!=drive||!cardUp||!b||!dmaRead||!dmaSectors||!n||card.csd.sector_size!=512||uint64_t(sector)+n>card.csd.capacity){
            if(captureIoDepth59){
                ++captureWriteFaults59;
                Serial.printf("[CAP59R4][SD] invalid write sector=%lu count=%u\n",(unsigned long)sector,n);
                captureQuarantine59();
            }
            return RES_PARERR;
        }
        while(n){
            const unsigned chunk=std::min(n,captureIoDepth59?std::min(dmaSectors,CaptureWriteSectors59):dmaSectors);
            memcpy(dmaRead,b,chunk*512u);
            const esp_err_t e=sdmmc_write_sectors(&card,dmaRead,sector,chunk);
            if(e!=ESP_OK){
                Serial.printf("[SD91] write failed sector=%lu err=%s\n",(unsigned long)sector,esp_err_to_name(e));
                if(captureIoDepth59){
                    ++captureWriteFaults59;
                    Serial.printf("[CAP59R4][SD] write failed sector=%lu count=%u esp=%d (%s); no retry\n",(unsigned long)sector,chunk,int(e),esp_err_to_name(e));
                    captureQuarantine59();
                }
                return RES_ERROR;
            }
            b+=chunk*512u;
            sector+=chunk;
            n-=chunk;
        }
        return RES_OK;
    }
    static DRESULT ioctl(BYTE p,BYTE cmd,void *b){
        if(p!=drive||!cardUp)return RES_NOTRDY;
        switch(cmd){
            case CTRL_SYNC:return RES_OK;
            case GET_SECTOR_COUNT:if(b){
                *(DWORD*)b=card.csd.capacity;
                return RES_OK;
            }
            break;
            case GET_SECTOR_SIZE:if(b){
                *(WORD*)b=card.csd.sector_size;
                return RES_OK;
            }
            break;
            case GET_BLOCK_SIZE:if(b){
                *(DWORD*)b=1;
                return RES_OK;
            }
            break;
            default:++rejected;
            if(captureIoDepth59){
                ++captureDenied59;
                Serial.printf("[CAP59R4][SD] ioctl denied cmd=%u\n",unsigned(cmd));
            }
            return RES_WRPRT;// includes TRIM
        }
        return RES_PARERR;
    }
    static const ff_diskio_impl_t driver={
        status,status,read,writeSectors,ioctl
    };
    static void msg(const char *s){
        snprintf(message,sizeof(message),"%s",s);
        Serial.printf("[SD] %s\n",message);
    }
    static bool full(char *out,size_t cap,const char *p){
        if (!FileOps143::projectPath(p)) return false;
        int n=snprintf(out,cap,"%s%s",prefix,p);
        return n>=0&&size_t(n)<cap;
    }
    static uint32_t captureMountEpoch59=0;
    uint32_t captureEpoch59(){
        return captureMountEpoch59;
    }
    void unmount(){
        ++captureMountEpoch59;
        if(drive!=0xff){
            f_mount(nullptr,prefix,0);
            ff_diskio_unregister(drive);
            drive=0xff;
        }
        mounted=cardUp=false;
        capacity=0;
        msg("SD not mounted");
    }
    bool mount(){
        Serial.printf("[RC45][SD] wifiStarted=%d slotClaimed=%d slotReady=%d slotFault=%d\n",wifiStarted,slotClaimed,slotReady,slotFault);
        if(mounted)return true;
        if(slotFault){
            msg("SD slot init failed; restart before retry");
            return false;
        }
        if(networkLocked()){
            msg("SD slot 0 already occupied; SD refused");
            return false;
        }
        if(wifiStarted && sdmmc_host_get_slot_width(HostedSlot)==0){
            msg("Hosted slot 1 not ready; SD refused");
            return false;
        }
        unmount();
        if(!dmaRead){
            for(unsigned n=8;n;n/=2){
                dmaRead=(uint8_t*)heap_caps_aligned_alloc(64,n*512,MALLOC_CAP_DMA|MALLOC_CAP_INTERNAL);
                if(dmaRead){
                    dmaSectors=n;
                    break;
                }
            }
        }
        if(!dmaRead){
            msg("No internal DMA buffer");
            return false;
        }
        if(!power){
            sd_pwr_ctrl_ldo_config_t pc={
            };
            pc.ldo_chan_id=4;
            esp_err_t e=sd_pwr_ctrl_new_on_chip_ldo(&pc,&power);
            if(e!=ESP_OK){
                msg("LDO4 failed; reboot before retry");
                return false;
            }
        }
        sdmmc_host_t host=SDMMC_HOST_DEFAULT();
        host.slot=StorageSlot;
        host.flags=SDMMC_HOST_FLAG_4BIT;
        host.max_freq_khz=StorageFreqKHz59;
        host.pwr_ctrl_handle=power;
        sdmmc_slot_config_t slot=SDMMC_SLOT_CONFIG_DEFAULT();
        slot.width=4;
        slot.clk=(gpio_num_t)Board::SdClk;
        slot.cmd=(gpio_num_t)Board::SdCmd;
        slot.d0=(gpio_num_t)Board::SdD0;
        slot.d1=(gpio_num_t)Board::SdD1;
        slot.d2=(gpio_num_t)Board::SdD2;
        slot.d3=(gpio_num_t)Board::SdD3;
        esp_err_t e=ESP_OK;
        if(!slotReady){
            if(sdmmc_host_get_slot_width(StorageSlot)!=0){
                msg("SD slot 0 already occupied; SD refused");
                return false;
            }
            e=sdmmc_host_init();// idempotent on IDF 5.5
            if(e==ESP_OK){
                slotClaimed=true;
                e=sdmmc_host_init_slot(StorageSlot,&slot);
            }
            if(e!=ESP_OK){
                slotFault=true;
                snprintf(message,sizeof(message),"SD slot 0 init failed: %s",esp_err_to_name(e));
                Serial.println(message);
                return false;
            }
            slotReady=true;
        }
        Serial.printf("[CAP59R4][SD] storage slot=%d requested_kHz=%u capture_write_sectors=%u\n",StorageSlot,StorageFreqKHz59,CaptureWriteSectors59);
        e=sdmmc_card_init(&host,&card);
        if(e!=ESP_OK){
            unmount();
            snprintf(message,sizeof(message),"SD init failed: %s",esp_err_to_name(e));
            Serial.println(message);
            return false;
        }
        cardUp=true;
        if(ff_diskio_get_drive(&drive)!=ESP_OK){
            drive=0xff;
            unmount();
            msg("No FAT drive available");
            return false;
        }
        snprintf(prefix,sizeof(prefix),"%u:",unsigned(drive));
        ff_diskio_register(drive,&driver);
        FRESULT r=f_mount(&fs,prefix,1);
        if(r!=FR_OK){
            unmount();
            snprintf(message,sizeof(message),"FAT mount error %d; never format",int(r));
            Serial.println(message);
            return false;
        }
        mounted=true;
        capacity=uint64_t(card.csd.capacity)*card.csd.sector_size;
        msg(captureWriteLocked?"FAT mounted | read-only after SD error | reboot to unlock":"FAT mounted | explicit file actions | no format");
        return true;
    }
    // Only called after all local capture FIL objects are no longer in use and
    // all scoped write gates are closed. Do not reset the shared SDMMC host or C6.
    static void captureRecover59(){
        if(!captureRecoverPending||writing)return;
        captureRecoverPending=false;
        if(!mounted||drive==0xff||!cardUp)return;
        ++captureMountEpoch59;
        mounted=false;
        const FRESULT detached=f_mount(nullptr,prefix,0);
        FRESULT attached=detached;
        if(detached==FR_OK){
            memset(&fs,0,sizeof fs);
            attached=f_mount(&fs,prefix,1);
            mounted=attached==FR_OK;
        }
        Serial.printf("[CAP59R4] FAT read-only recovery detach=%d mount=%d mounted=%u epoch=%lu\n",int(detached),int(attached),unsigned(mounted),(unsigned long)captureMountEpoch59);
        msg(mounted?"SD read-only after write error; recover captures before reboot":"SD recovery failed; reboot after downloading RAM capture");
    }
    // free-space and read-speed diagnostics. Never open the write gate.
    bool space24(uint64_t& freeBytes) {
        freeBytes=0;
        if (!mounted || writing) return false;
        DWORD clusters=0;
        FATFS* volume=nullptr;
        if (f_getfree(prefix,&clusters,&volume)!=FR_OK || !volume) return false;
        const uint64_t bytes=uint64_t(clusters)*volume->csize*card.csd.sector_size;
        if (bytes>capacity) return false;
        freeBytes=bytes;
        return true;
    }
    bool readProbe24(uint8_t* scratch, size_t cap, unsigned& bytes) {
        bytes=0;
        if (!mounted || writing || !scratch || card.csd.sector_size!=512) return false;
        const unsigned sectors=unsigned(std::min<uint64_t>(128,std::min<uint64_t>(cap/512,card.csd.capacity)));
        if (!sectors || read(drive,scratch,0,sectors)!=RES_OK) return false;
        bytes=sectors*512;
        return true;
    }
    // The physical write gate always returns to protected state, including failures.
    struct WriteScope143 {
        WriteScope143() {
            writing = !captureWriteLocked;
        }
        ~WriteScope143() {
            writing = false;
        }
        WriteScope143(const WriteScope143&) = delete;
        WriteScope143& operator=(const WriteScope143&) = delete;
    };

    // publish a new source only after a staged file has been synced,
    // closed, and compared byte for byte. Never overwrite or remove artifacts.
    static bool sourceMatches27(const char* qualified, const char* data, size_t size) {
        FIL file = {
        };
        if (f_open(&file, qualified, FA_READ | FA_OPEN_EXISTING) != FR_OK) return false;
        bool ok = uint64_t(f_size(&file)) == size;
        uint8_t block[256];
        for (size_t offset = 0; ok && offset < size;) {
            const UINT count = UINT(std::min<size_t>(sizeof block, size - offset));
            UINT got = 0;
            ok = f_read(&file, block, count, &got) == FR_OK && got == count &&
            !memcmp(block, data + offset, count);
            offset += count;
        }
        const bool closed = f_close(&file) == FR_OK;
        return ok && closed;
    }
    bool saveNewSource(const char* path, const char* data, size_t n) {
        if (!mounted || writing || captureWriteLocked || !path || !data || !n) return false;
        // has an independent, narrowly scoped immutable record format. The
        // generic rename/delete/copy policy is NOT expanded to .K7 records.
        const bool record46 = Cassette46::pathAllowed(path);
        const bool label46 = Cassette46::labelAllowed(path);
        const bool protect461 = Cassette46::protectionAllowed(path);
        if (record46) {
            Cassette46::Payload payload;
            Cassette46::Record record;
            if (!Cassette46::unpack(data,n,payload) ||
            !Cassette46::parseLeaf(strrchr(path,'/')+1,record) ||
            record.type != payload.type || record.length != Cassette46::duration(payload.size)) return false;
        }
        else if (protect461) {
            if (!Cassette46::validProtection(data,n)) return false;
        }
        else if (label46) {
            if (!Cassette46::validLabel(data,n)) return false;
        }
        else {
            if (n>8192 || !FileBrowser7::printable(data,n)) return false;
            const bool asmPath = !strncmp(path,"/MEX68K/asm/",12);
            const bool basicPath = !strncmp(path,"/MEX68K/basic/",14);
            const bool tapePath = !strncmp(path,"/MEX68K/tapes/basic/",20);
            if ((!asmPath&&!basicPath&&!tapePath)||!FileOps143::mutablePath(path)) return false;
        }
        char dest[520], stage[520], otherStage[520], parent[FileBrowser7::PathSize] = {
        }, qualified[520];
        if (!full(dest, sizeof dest, path)) return false;
        const int len = snprintf(stage, sizeof stage, "%s.MEX27-PENDING", dest);
        if (len < 0 || size_t(len) >= sizeof stage) return false;
        const int otherLen = snprintf(otherStage, sizeof otherStage, "%s.MEX28-PENDING", dest);
        if (otherLen < 0 || size_t(otherLen) >= sizeof otherStage) return false;
        const size_t parentLen = size_t(strrchr(path, '/') - path);
        if (parentLen >= sizeof parent) return false;
        memcpy(parent, path, parentLen);
        FILINFO info = {
        };
        if (!full(qualified, sizeof qualified, parent) || f_stat(qualified, &info) != FR_OK ||
        !(info.fattrib & AM_DIR) || (info.fattrib & (AM_RDO | AM_HID | AM_SYS))) return false;
        if (f_stat(dest, &info) != FR_NO_FILE || f_stat(stage, &info) != FR_NO_FILE ||
        f_stat(otherStage, &info) != FR_NO_FILE) {
            msg("SD: destination or pending file exists; inspect on PC");
            return false;
        }
        FIL file = {
        };
        bool ok = false;
        UINT written = 0;
        {
            WriteScope143 scope;
            if (f_open(&file, stage, FA_WRITE | FA_CREATE_NEW) == FR_OK) {
                ok = f_write(&file, data, n, &written) == FR_OK && written == n;
                const bool synced = f_sync(&file) == FR_OK;
                const bool closed = f_close(&file) == FR_OK;
                ok = ok && synced && closed;
            }
        }
        if (!ok || !sourceMatches27(stage, data, n) || f_stat(dest, &info) != FR_NO_FILE) {
            Serial.printf("[SD27] pending retained: %s bytes=%u\n", stage, written);
            msg("SD: stage failed; inspect pending file on PC");
            return false;
        }
        FRESULT result;
        {
            WriteScope143 scope;
            result = f_rename(stage, dest);
        }
        ok = result == FR_OK && f_stat(stage, &info) == FR_NO_FILE && sourceMatches27(dest, data, n);
        Serial.printf("[SD27] publish result=%d ok=%u path=%s\n", int(result), unsigned(ok), path);
        if (!ok) msg("SD: publish uncertain; inspect files on PC");
        return ok;
    }
    // Recovery of a source publication uses the actual current draft as
    // the reference. Only an exact byte-for-byte match may be published.
    bool recoverSource28(const char* path, const char* data, size_t n) {
        if (!mounted || writing || captureWriteLocked || !path || !data || !n || n > 8192 ||
        !FileBrowser7::printable(data, n) || !FileOps143::mutablePath(path) ||
        (strncmp(path, "/MEX68K/asm/", 12) && strncmp(path, "/MEX68K/basic/", 14))) return false;
        char dest[520], stage[520], otherStage[520], parent[FileBrowser7::PathSize] = {
        }, qualified[520];
        if (!full(dest, sizeof dest, path)) return false;
        const int len = snprintf(stage, sizeof stage, "%s.MEX27-PENDING", dest);
        const int otherLen = snprintf(otherStage, sizeof otherStage, "%s.MEX28-PENDING", dest);
        if (len < 0 || size_t(len) >= sizeof stage || otherLen < 0 || size_t(otherLen) >= sizeof otherStage) return false;
        const size_t parentLen = size_t(strrchr(path, '/') - path);
        if (parentLen >= sizeof parent) return false;
        memcpy(parent, path, parentLen);
        FILINFO info = {
        };
        if (!full(qualified, sizeof qualified, parent) || f_stat(qualified, &info) != FR_OK ||
        !(info.fattrib & AM_DIR) || (info.fattrib & (AM_RDO | AM_HID | AM_SYS)) ||
        f_stat(otherStage, &info) != FR_NO_FILE || f_stat(dest, &info) != FR_NO_FILE ||
        f_stat(stage, &info) != FR_OK || (info.fattrib & (AM_DIR | AM_RDO | AM_HID | AM_SYS)) ||
        uint64_t(info.fsize) != n || !sourceMatches27(stage, data, n) ||
        f_stat(dest, &info) != FR_NO_FILE) return false;
        FRESULT result;
        {
            WriteScope143 scope;
            result = f_rename(stage, dest);
        }
        const bool ok = result == FR_OK && f_stat(stage, &info) == FR_NO_FILE && sourceMatches27(dest, data, n);
        Serial.printf("[SD28] source recovery result=%d ok=%u\n", int(result), unsigned(ok));
        return ok;
    }
    static bool currentFile143(const char* path, uint64_t expected, char* p, size_t cap) {
        FILINFO info = {
        };
        return mounted && !writing && !captureWriteLocked && FileOps143::mutablePath(path) && full(p, cap, path) &&
        f_stat(p, &info) == FR_OK && !(info.fattrib & (AM_DIR | AM_RDO | AM_HID | AM_SYS)) &&
        uint64_t(info.fsize) == expected && !strcasecmp(info.fname, strrchr(path, '/') + 1);
    }
    static bool newPath143(const char* path, char* p, size_t cap) {
        FILINFO info = {
        };
        return full(p, cap, path) && f_stat(p, &info) == FR_NO_FILE;
    }
    bool readChunk143(const char* path, uint64_t expected, size_t offset, uint8_t* data, size_t cap, size_t& got) {
        got = 0;
        if (!mounted || writing || !FileOps143::readPath(path) || !data || !cap || cap > FileOps143::Chunk ||
        expected > FileOps143::DownloadLimit || offset > expected) return false;
        FIL file = {
        };
        if (!openRead(file, path)) return false;
        const size_t count = std::min(cap, size_t(expected - offset));
        UINT n = 0;
        const bool ok = uint64_t(f_size(&file)) == expected && f_lseek(&file, offset) == FR_OK &&
        (!count || (f_read(&file, data, count, &n) == FR_OK && n == count));
        const bool closed = f_close(&file) == FR_OK;
        if (ok && closed) got = n;
        return ok && closed;
    }
    // keep a failed binary copy out of the final namespace. Both files
    // must be closed before publication; all comparisons are made read-only.
    static bool binaryMatches28(const char* src, const char* dst, uint64_t expected,
    uint8_t* scratch) {
        FIL in = {
        }, out = {
        };
        if (f_open(&in, src, FA_READ | FA_OPEN_EXISTING) != FR_OK) return false;
        bool ok = false;
        if (f_open(&out, dst, FA_READ | FA_OPEN_EXISTING) == FR_OK) {
            ok = uint64_t(f_size(&in)) == expected && uint64_t(f_size(&out)) == expected;
            for (uint64_t left = expected; ok && left;) {
                const UINT count = UINT(std::min(left, uint64_t(FileOps143::Chunk)));
                UINT a = 0, b = 0;
                ok = f_read(&in, scratch, count, &a) == FR_OK && a == count &&
                f_read(&out, scratch + FileOps143::Chunk, count, &b) == FR_OK && b == count &&
                !memcmp(scratch, scratch + FileOps143::Chunk, count);
                left -= count;
            }
            const bool closed = f_close(&out) == FR_OK;
            ok = ok && closed;
        }
        const bool closed = f_close(&in) == FR_OK;
        return ok && closed;
    }
    static bool binaryPaths28(const char* source, const char* name, uint64_t expected,
    char* src, char* dst, char* stage, size_t cap) {
        char dest[FileBrowser7::PathSize];
        if (expected > FileOps143::CopyLimit || !currentFile143(source, expected, src, cap) ||
        !FileOps143::destination(source, name, dest, sizeof dest) || !newPath143(dest, dst, cap)) return false;
        const int n = snprintf(stage, cap, "%s.MEX27-PENDING", dst);
        FILINFO info = {
        };
        if (n < 0 || size_t(n) >= cap || f_stat(stage, &info) != FR_NO_FILE) return false;
        const int next = snprintf(stage, cap, "%s.MEX28-PENDING", dst);
        return next >= 0 && size_t(next) < cap;
    }
    static bool publishBinary28(const char* src, const char* dst, const char* stage,
    uint64_t expected, uint8_t* scratch) {
        FILINFO info = {
        };
        if (f_stat(stage, &info) != FR_OK || (info.fattrib & (AM_DIR | AM_RDO | AM_HID | AM_SYS)) ||
        uint64_t(info.fsize) != expected || !binaryMatches28(src, stage, expected, scratch) ||
        f_stat(dst, &info) != FR_NO_FILE) return false;
        FRESULT result;
        {
            WriteScope143 scope;
            result = f_rename(stage, dst);
        }
        const bool ok = result == FR_OK && f_stat(stage, &info) == FR_NO_FILE &&
        binaryMatches28(src, dst, expected, scratch);
        Serial.printf("[SD28] publish result=%d ok=%u\n", int(result), unsigned(ok));
        if (!ok) msg("SD: publication uncertain; inspect on PC");
        return ok;
    }
    bool copy143(const char* source, const char* name, uint64_t expected, uint8_t* scratch) {
        char src[520], dst[520], stage[520];
        FILINFO info = {
        };
        if (!scratch || !binaryPaths28(source, name, expected, src, dst, stage, sizeof src) ||
        f_stat(stage, &info) != FR_NO_FILE) return false;
        FIL in = {
        }, out = {
        };
        if (f_open(&in, src, FA_READ | FA_OPEN_EXISTING) != FR_OK) return false;
        bool ok = uint64_t(f_size(&in)) == expected;
        if (ok) {
            WriteScope143 scope;
            ok = f_open(&out, stage, FA_WRITE | FA_CREATE_NEW) == FR_OK;
            if (ok) {
                for (uint64_t left = expected; ok && left;) {
                    const UINT count = UINT(std::min(left, uint64_t(FileOps143::Chunk)));
                    UINT n = 0, written = 0;
                    ok = f_read(&in, scratch, count, &n) == FR_OK && n == count &&
                    f_write(&out, scratch, n, &written) == FR_OK && written == n;
                    left -= count;
                }
                const bool synced = f_sync(&out) == FR_OK;
                const bool closed = f_close(&out) == FR_OK;
                ok = ok && synced && closed;
            }
        }
        const bool closed = f_close(&in) == FR_OK;
        ok = ok && closed && publishBinary28(src, dst, stage, expected, scratch);
        if (!ok) msg("SD: copy failed; inspect .MEX28-PENDING on PC");
        return ok;
    }
    // Explicit recovery only: the original is still present and must match every
    // byte of the pending copy. No recreation, truncation or deletion on failure.
    bool recoverCopy28(const char* source, const char* name, uint64_t expected, uint8_t* scratch) {
        char src[520], dst[520], stage[520];
        if (!scratch || !binaryPaths28(source, name, expected, src, dst, stage, sizeof src)) return false;
        return publishBinary28(src, dst, stage, expected, scratch);
    }
    bool mkdir26(const char* parent,const char* name) {
        char dest[FileBrowser7::PathSize], src[520], dst[520];
        FILINFO info={
        };
        if (!mounted || writing || captureWriteLocked || !FileOps143::folderDestination(parent,name,dest,sizeof dest) ||
        !full(src,sizeof src,parent) || f_stat(src,&info)!=FR_OK || !(info.fattrib&AM_DIR) ||
        (info.fattrib&(AM_RDO|AM_HID|AM_SYS)) || !newPath143(dest,dst,sizeof dst)) return false;
        FRESULT result;
        {
            WriteScope143 scope;
            result=f_mkdir(dst);
        }
        const bool ok=result==FR_OK && f_stat(dst,&info)==FR_OK && (info.fattrib&AM_DIR);
        Serial.printf("[FILES26] mkdir result=%d ok=%u\n",int(result),unsigned(ok));
        return ok;
    }
    bool rename143(const char* source, const char* name, uint64_t expected) {
        char dest[FileBrowser7::PathSize], src[520], dst[520];
        if (!currentFile143(source, expected, src, sizeof src) ||
        !FileOps143::destination(source, name, dest, sizeof dest) || !newPath143(dest, dst, sizeof dst)) return false;
        FRESULT result;
        {
            WriteScope143 scope;
            result = f_rename(src, dst);
        }
        FILINFO info = {
        };
        const bool ok = result == FR_OK && f_stat(dst, &info) == FR_OK && uint64_t(info.fsize) == expected &&
        f_stat(src, &info) == FR_NO_FILE;
        Serial.printf("[FILES143] rename result=%d ok=%u\n", int(result), unsigned(ok));
        return ok;
    }
    bool delete143(const char* source, const char* name, uint64_t expected) {
        char src[520];
        if (!FileOps143::confirmedName(source, name) || !currentFile143(source, expected, src, sizeof src)) return false;
        FRESULT result;
        {
            WriteScope143 scope;
            result = f_unlink(src);
        }
        FILINFO info = {
        };
        const bool ok = result == FR_OK && f_stat(src, &info) == FR_NO_FILE;
        Serial.printf("[FILES143] delete result=%d ok=%u\n", int(result), unsigned(ok));
        return ok;
    }
    // Separate namespace: never extend generic source mutation permissions.
    static char captureErrorText59[112]="";
    const char* captureError59(){
        return captureErrorText59;
    }
    static bool captureFail59(const char* phase,const char* path=nullptr,int fat=-1){
        if(fat>=0)snprintf(captureErrorText59,sizeof captureErrorText59,"%s (FAT %d)",phase,fat);
        else snprintf(captureErrorText59,sizeof captureErrorText59,"%s",phase);
        Serial.printf("[CAP59R4] FAIL %s path=%s readFaults=%u writeFaults=%u denied=%u mounted=%u gate=%u\n",captureErrorText59,path?path:"-",captureReadFaults59,captureWriteFaults59,captureDenied59,unsigned(mounted),unsigned(writing));
        return false;
    }
    static FRESULT captureStat59(const char* q,FILINFO* info,const char* phase) {
        FRESULT rc=f_stat(q,info);
        Serial.printf("[CAP59R4] %s f_stat path=%s FAT=%d attr=%02X\n",phase,q,int(rc),rc==FR_OK?unsigned(info->fattrib):0u);
        if(rc==FR_DISK_ERR&&!writing&&!captureDenied59&&!captureWriteFaults59){
            // Retry only metadata READ. A failed mkdir/write is never repeated here.
            *info=FILINFO{
            };
            rc=f_stat(q,info);
            Serial.printf("[CAP59R4] %s stat retry path=%s FAT=%d attr=%02X\n",phase,q,int(rc),rc==FR_OK?unsigned(info->fattrib):0u);
        }
        return rc;
    }
    static bool captureDir59(const char* p, bool create) {
        char q[520];
        FILINFO info={
        };
        if(!mounted)return captureFail59("SD not mounted",p);
        if(writing)return captureFail59("SD busy",p);
        if(create&&captureWriteLocked)return captureFail59("SD read-only after write error; reboot",p);
        if(!full(q,sizeof q,p))return captureFail59("Invalid capture path",p);
        FRESULT result=captureStat59(q,&info,"folder before");
        if(result==FR_NO_FILE&&create){
            {
                WriteScope143 scope;
                result=f_mkdir(q);
            }
            Serial.printf("[CAP59R4] folder mkdir path=%s FAT=%d\n",q,int(result));
            if(result!=FR_OK&&result!=FR_EXIST){
                if(result==FR_DISK_ERR)captureQuarantine59();
                return captureFail59("Create folder",p,int(result));
            }
            result=captureStat59(q,&info,"folder after mkdir");
        }
        if(result!=FR_OK)return captureFail59("Read folder",p,int(result));
        if(!(info.fattrib&AM_DIR))return captureFail59("Folder name is a file",p);
        if(info.fattrib&(AM_RDO|AM_HID|AM_SYS))return captureFail59("Protected folder",p);
        return true;
    }
    bool captureList59(const char* path,Entry* out,unsigned limit,unsigned skip,unsigned& n,bool& complete){
        CaptureIo59 io("list",path);
        captureErrorText59[0]=0;
        n=0;
        complete=false;
        char p[520];
        FILINFO info={
        };
        FF_DIR dir={
        };
        if(!mounted||writing||!path||!out||!limit||limit>32||
        (strcmp(path,Capture59::Root)&&!Capture59::directory(path))||!full(p,sizeof p,path))return captureFail59("SD unavailable or invalid catalogue path",path);
        auto status=captureStat59(p,&info,"list folder");
        if((status==FR_NO_FILE||status==FR_NO_PATH)&&!strcmp(path,Capture59::Root)){
            complete=true;
            return true;
        }
        if(status!=FR_OK)return captureFail59("List folder stat",path,int(status));
        if(!(info.fattrib&AM_DIR))return captureFail59("Folder name is a file",path);
        const FRESULT opened=f_opendir(&dir,p);
        if(opened!=FR_OK)return captureFail59("Open list folder",path,int(opened));
        bool ok=true;
        while(n<limit){
            const FRESULT rr=f_readdir(&dir,&info);
            if(rr!=FR_OK){
                captureFail59("Read directory entries",path,int(rr));
                ok=false;
                break;
            }
            if(!info.fname[0]){
                complete=true;
                break;
            }
            if(!strcmp(info.fname,".")||!strcmp(info.fname,".."))continue;
            if(skip){
                --skip;
                continue;
            }
            snprintf(out[n].name,sizeof out[n].name,"%s",info.fname);
            out[n].directory=(info.fattrib&AM_DIR)!=0;
            out[n++].bytes=info.fsize;
        }
        const FRESULT closed=f_closedir(&dir);
        if(closed!=FR_OK&&ok)return captureFail59("Close list folder",path,int(closed));
        return ok&&closed==FR_OK;
    }
    bool captureStart59(char* name,size_t cap){
        CaptureIo59 io("start session");
        captureErrorText59[0]=0;
        if(!name||cap<13)return captureFail59("Session name buffer");
        name[0]=0;
        if(captureWriteLocked)return captureFail59("SD read-only after write error; reboot");
        if(!captureDir59("/MEX68K",true)||!captureDir59(Capture59::Root,true))return false;
        char candidate[13],p[80],q[520];
        FILINFO info={
        };
        bool shortNames=false;
        for(unsigned i=1;i<=Capture59::MaxSession;++i){
            // Both naming modes share the number space; never reuse an existing session.
            snprintf(candidate,sizeof candidate,"S%04u",i);
            snprintf(p,sizeof p,"%s/%s",Capture59::Root,candidate);
            if(!full(q,sizeof q,p))return captureFail59("Invalid session path",p);
            FRESULT rc=captureStat59(q,&info,"short session");
            if(rc==FR_OK)continue;
            if(rc!=FR_NO_FILE)return captureFail59("Read short session",p,int(rc));
            if(!shortNames){
                snprintf(candidate,sizeof candidate,"SESSION_%04u",i);
                snprintf(p,sizeof p,"%s/%s",Capture59::Root,candidate);
                if(!full(q,sizeof q,p))return captureFail59("Invalid session path",p);
                rc=captureStat59(q,&info,"long session");
                if(rc==FR_OK)continue;
                if(rc==FR_INVALID_NAME){
                    shortNames=true;
                    --i;
                    continue;
                }
                if(rc!=FR_NO_FILE)return captureFail59("Read session",p,int(rc));
            }
            {
                WriteScope143 scope;
                rc=f_mkdir(q);
            }
            Serial.printf("[CAP59R4] session mkdir path=%s FAT=%d\n",q,int(rc));
            if(rc==FR_INVALID_NAME&&!shortNames){
                shortNames=true;
                --i;
                continue;
            }
            if(rc==FR_EXIST)continue;
            if(rc!=FR_OK){
                if(rc==FR_DISK_ERR)captureQuarantine59();
                return captureFail59("Create session",p,int(rc));
            }
            if(!captureDir59(p,false))return false;
            snprintf(name,cap,"%s",candidate);
            Serial.printf("[CAP59R4] session=%s short=%u\n",name,unsigned(shortNames));
            return true;
        }
        return captureFail59("Session limit reached");
    }
    bool captureCheckSession59(const char* name){
        CaptureIo59 io("preflight",name);
        captureErrorText59[0]=0;
        if(captureWriteLocked)return captureFail59("SD read-only after write error; reboot",name);
        if(!Capture59::session(name))return captureFail59("Invalid session name",name);
        char path[80];
        snprintf(path,sizeof path,"%s/%s",Capture59::Root,name);
        return captureDir59(path,false);
    }
    bool captureInfo59(const char* path,uint64_t& size){
        CaptureIo59 io("image info",path);
        size=0;
        char q[520];
        FILINFO info={
        };
        if(!mounted||writing||!Capture59::path(path)||!full(q,sizeof q,path)||f_stat(q,&info)!=FR_OK||
        (info.fattrib&(AM_DIR|AM_RDO|AM_HID|AM_SYS))||info.fsize<4||info.fsize>Capture59::MaxJpeg)return false;
        size=info.fsize;
        return true;
    }
    bool captureSave59(const char* path,const uint8_t* data,size_t n){
        CaptureIo59 io("save JPEG",path);
        captureErrorText59[0]=0;
        Serial.printf("[CAP59R4] JPEG bytes=%u\n",unsigned(n));
        if(!mounted)return captureFail59("SD not mounted",path);
        if(writing)return captureFail59("SD busy",path);
        if(captureWriteLocked)return captureFail59("SD read-only after write error; reboot",path);
        if(!Capture59::path(path)||!Capture59::jpeg(data,n))return captureFail59("Invalid JPEG or path",path);
        char dest[520],stage[520],parent[80]={
        };
        FILINFO info={
        };
        const char* leaf=strrchr(path,'/')+1;
        memcpy(parent,path,size_t(leaf-path-1));
        if(!captureDir59(parent,false))return false;
        if(!full(dest,sizeof dest,path))return captureFail59("Invalid destination",path);
        // In short-name mode the temporary file also has a legal 8.3 name.
        const int len=strlen(parent+17)==5?snprintf(stage,sizeof stage,"%s%s/%.4s.TMP",prefix,parent,leaf):snprintf(stage,sizeof stage,"%s.PENDING",dest);
        if(len<0||len>=int(sizeof stage))return captureFail59("Invalid temporary path",path);
        FRESULT rc=captureStat59(dest,&info,"destination check");
        if(rc!=FR_NO_FILE)return captureFail59("Destination not free",path,int(rc));
        rc=captureStat59(stage,&info,"temporary check");
        if(rc!=FR_NO_FILE)return captureFail59("Temporary file not free",path,int(rc));
        FIL file={
        };
        UINT written=0;
        FRESULT synced=FR_OK,closed=FR_OK;
        bool didSync=false,didClose=false;
        {
            WriteScope143 scope;
            rc=f_open(&file,stage,FA_WRITE|FA_CREATE_NEW);
            Serial.printf("[CAP59R4] open stage path=%s FAT=%d\n",stage,int(rc));
            if(rc==FR_OK){
                rc=f_write(&file,data,n,&written);
                // f_close implicitly calls f_sync. Neither may run after an uncertain
                // transfer; detach invalidates the handle and dirty FAT window instead.
                if(rc!=FR_OK||captureWriteLocked){
                    captureQuarantine59();
                }
                else {
                    didSync=true;
                    synced=f_sync(&file);
                    if(synced!=FR_OK||captureWriteLocked)captureQuarantine59();
                    else {
                        didClose=true;
                        closed=f_close(&file);
                        if(closed!=FR_OK||captureWriteLocked)captureQuarantine59();
                    }
                }
                Serial.printf("[CAP59R4] write FAT=%d bytes=%u sync FAT=%d close FAT=%d quarantine=%u (sync/close skipped after fault)\n",int(rc),unsigned(written),didSync?int(synced):-1,didClose?int(closed):-1,unsigned(captureWriteLocked));
            }
            else {
                if(rc==FR_DISK_ERR)captureQuarantine59();
                return captureFail59("Open JPEG temporary file",path,int(rc));
            }
        }
        if(rc!=FR_OK)return captureFail59("Write JPEG",path,int(rc));
        if(written!=n)return captureFail59("SD full or short write",path);
        if(synced!=FR_OK)return captureFail59("Sync JPEG",path,int(synced));
        if(closed!=FR_OK)return captureFail59("Close JPEG",path,int(closed));
        if(captureWriteLocked)return captureFail59("SD read-only after write error; reboot",path);
        if(!sourceMatches27(stage,reinterpret_cast<const char*>(data),n))return captureFail59("Verify temporary JPEG",path);
        rc=captureStat59(dest,&info,"publication check");
        if(rc!=FR_NO_FILE)return captureFail59("Destination not free",path,int(rc));
        {
            WriteScope143 scope;
            rc=f_rename(stage,dest);
        }
        Serial.printf("[CAP59R4] publish FAT=%d\n",int(rc));
        if(rc!=FR_OK){
            if(rc==FR_DISK_ERR)captureQuarantine59();
            return captureFail59("Publish JPEG",path,int(rc));
        }
        if(!sourceMatches27(dest,reinterpret_cast<const char*>(data),n))return captureFail59("Verify saved JPEG",path);
        Serial.printf("[CAP59R4] verified JPEG path=%s bytes=%u\n",path,unsigned(n));
        return true;
    }
    bool captureDelete59(const char* path,uint64_t expected){
        uint64_t actual=0;
        char q[520];
        CaptureIo59 io("delete",path);
        if(captureWriteLocked||!captureInfo59(path,actual)||actual!=expected||!full(q,sizeof q,path))return false;
        {
            WriteScope143 scope;
            const auto rc=f_unlink(q);
            if(rc!=FR_OK){
                if(rc==FR_DISK_ERR)captureQuarantine59();
                return captureFail59("Delete JPEG",path,int(rc));
            }
        }
        FILINFO info={
        };
        return f_stat(q,&info)==FR_NO_FILE;
    }
    bool openRead(FIL &file,const char *path){
        char p[520];
        return mounted&&path&&path[0]=='/'&&full(p,sizeof(p),path)&&f_open(&file,p,FA_READ|FA_OPEN_EXISTING)==FR_OK;
    }
    bool readExact(const char* path,uint8_t* dst,size_t n){
        FIL f={
        };
        if(!openRead(f,path))return false;
        UINT got=0;
        bool ok=f_size(&f)==n&&f_read(&f,dst,n,&got)==FR_OK&&got==n;
        f_close(&f);
        return ok;
    }
    bool readText(const char* path,char* dst,size_t cap,size_t &n){
        n=0;
        FIL f={
        };
        if(!cap||!openRead(f,path))return false;
        UINT got=0;
        bool ok=f_size(&f)<cap&&f_read(&f,dst,f_size(&f),&got)==FR_OK&&got==f_size(&f);
        const FRESULT closed=f_close(&f);
        ok=ok&&closed==FR_OK;
        if(ok){
            n=got;
            dst[n]=0;
        }
        return ok;
    }
    unsigned list(const char* path, Entry* out, unsigned limit, unsigned skip,
    bool directories, bool* complete) {
        if (complete) *complete = false;
        char p[520];
        FF_DIR dir = {
        };
        if (!mounted || !full(p,sizeof p,path) || f_opendir(&dir,p) != FR_OK) return 0;
        unsigned n = 0;
        FILINFO info = {
        };
        while (n < limit) {
            if (f_readdir(&dir,&info) != FR_OK) break;
            if (!info.fname[0]) {
                if (complete) *complete = true;
                break;
            }
            if (!strcmp(info.fname,".") || !strcmp(info.fname,"..")) continue;
            if ((info.fattrib & AM_DIR) && !directories) continue;
            if (strlen(info.fname) >= sizeof(out[n].name)) continue;
            if (skip) {
                --skip;
                continue;
            }
            snprintf(out[n].name,sizeof out[n].name,"%s",info.fname);
            out[n].directory = (info.fattrib & AM_DIR) != 0;
            out[n++].bytes = info.fsize;
        }
        f_closedir(&dir);
        return n;
    }
}
