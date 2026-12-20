// MEX68KECB P4 cassette, audio and enlarged debugger; TUTOR & BASIC Studio, advanced memory explorer, power and LCD safeguards.
// UI transaction and dedicated Musashi task share one machine mutex.
#include <Arduino.h>
#include <cstring>
#include <strings.h>
#include <algorithm>
using std::min;
using std::max;
#include <Preferences.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <esp_flash.h>
#include "MemoryExplorer52.h"
#include "FileBrowser7.h"
#include "FileOps143.h"
#include "FileSort132.h"
#include "FileShortcuts1321.h"
#include "Workspace141.h"
#include "BasicStudio8.h"
#include <mbedtls/sha256.h>
#include "P4_Board.h"
#include "GraphicsPolicy13.h"
#include "BootDiag131.h"
#include "P4_CpuBudget.h"
#include "CpuTask139.h"
#include "Qualification14.h"
#if defined(ARDUINO_ARCH_ESP32) && !MEX_CPU_DUAL_CORE
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#endif
#include "ResourceDiag43.h"
#include "Perf138.h"
#include "FlashPolicy51.h"
#include "DraftPolicy16.h"
#include "P4_Display.h"
#include "P4_Touch.h"
#include "P4_ReadOnlySD.h"
#include "CaptureEncode59.h"
#include "TapeAudio9.h"
#include "Power44Sequence.h"
#include "MotorolaPhoto.h"
#include "HomeCrt21.h"
#include "HomeCrtText21.h"
#include "gfx.h"
#include "UiTypography.h"
#include "ActionColors.h"
#include "PowerMotorola.h"
#include "StudioRC3.h"
#include "ReleaseIdentity.h"
#include "DraftHistory.h"
#include "FreeTextEditor.h"
#include "StudioDraft42.h"
#include "StudioExamples42.h"
#include "StudioButtons.h"
#include "NavigationRC45.h"
#include "StudioIcons40.h"
#include "DisassemblyNav24.h"
#include "src/NativeAsm.h"
#include <new>
#include "WebStudioRC3.h"
#include "WifiConfig.h"
#include "src/Machine.h"
#include "src/TerminalScreen.h"
#include "src/SRecord.h"
#if __has_include("LocalTutorRom.h")
#include "LocalTutorRom.h"
#define LOCAL_TUTOR 1
#else
#define LOCAL_TUTOR 0
#endif
#if __has_include("LocalBasicRom.h")
#include "LocalBasicRom.h"
#define LOCAL_BASIC 1
#else
#define LOCAL_BASIC 0
#endif
namespace {
    using namespace gfx;
    constexpr auto bg=rgb(15,27,37), panel=rgb(32,53,69), blue=rgb(44,91,123), green=rgb(35,114,92), red=rgb(155,49,56), white=rgb(235,241,245), mint=rgb(132,235,166), amber=rgb(242,211,137), black=rgb(4,17,12);
    enum View {
        HOME, TERM, ASM, DEBUG, MEM, BASIC, FILES, DIAG, TAPE, LEARN, KNOWLEDGE, SETTINGS, MAINTENANCE, EXTENSIONS36, BOARD36, PROCESS42, COUNT };
    static_assert(unsigned(COUNT)==NavRC45::ScreenCount && unsigned(ASM)==NavRC45::Asm && unsigned(TAPE)==NavRC45::Tape, "Preserve Web view IDs");
    const char* namesFR[]={
        "Accueil","Studio TUTOR","Studio ASM","Débogueur","Mémoire","Studio BASIC","Fichiers","Diagnostic","Studio Cassette","Apprendre","Connaissances MC68000","Paramètres","Maintenance","Extensions","Carte électronique","Processus ASM"
    };
    const char* namesEN[]={
        "Home","Studio TUTOR","Studio ASM","Debugger","Memory","Studio BASIC","Files","Diagnostics","Tape Studio","Learn","MC68000 knowledge","Settings","Maintenance","Extensions","Circuit board","ASM process"
    };
    View view=HOME;
    bool lessonConfirm17=false, checkpointConfirm17=false;
    bool port2Active15=false;
    // explicit ACIA2 transmit queue. No automatic retries after disconnection.
    uint8_t* port2Queue19=nullptr;
    unsigned port2Size19=0, port2Sent19=0;
    uint32_t port2ProgressAt19=0;
    const char* port2Result19="idle";
    void port2Cancel19(const char* result) {
        if(port2Queue19){
            heap_caps_free(port2Queue19);
            port2Queue19=nullptr;
            port2Result19=result;
        }
    }
    void checkpointCancel19();
    void checkpointTick19();
    uint32_t port2At15=0;
    void port2Close15() {
        port2Cancel19("disconnected");
        if (port2Active15) mex_host_attach(0);
        port2Active15=false;
    }
    int tapeConfirm9=0;
    uint32_t tapeConfirmAt9=0;
    ResourceDiag43::Stats resources;
    Perf138::Stats perf138;
    CpuTask139::Controller cpu139;
    Qualification14::Stats qualification14;
    // Accessed only under cpu139 mutex after task creation.
    uint32_t cpuSlices139=0, cpuStack139=0, cpuStopEpoch139=0, cpuStopSeen139=0;
    int cpuActualCore139=-1;
    bool cpuFault139=false;
    uint32_t perfClock138() {
        return static_cast<uint32_t>(micros());
    }
    uint32_t viewChangedAt=0, diagLast=0, slowLast=0;
    int lastCpuState=-1;
    bool firstFrameAfterView=false;
    const char* viewId(View v) {
        static const char* const ids[]={
            "HOME","TERM","ASM","DEBUG","MEM","BASIC","FILES","DIAG","TAPE","LEARN","KNOWLEDGE","SETTINGS","MAINTENANCE","EXTENSIONS36","BOARD36","PROCESS42"
        };
        return ids[unsigned(v)];
    }
    bool autosaveEnabled=false;
    bool wifiRecovery39=false;
    static bool wifiAllowed39(bool requested, int resetReason) {
        // ESP_RST_PANIC=4 in esp_reset_reason_t. Keep user's stored preference.
        return requested && resetReason != 4;
    }
    uint32_t debugRefreshMs=250;
    uint32_t flashPhysical=0, flashConfigured=0, flashJedec=0;
    BootDiag131::Report flashReport;
    bool ppaBootQualified = false;
    uint32_t sdMountUs=0, wifiInitUs=0;
    uint32_t powerChangedAt=0;
    MemoryExplorer52::State memExplorer;
    void reportFlashSize() {
        for (unsigned i = 0; i < 3; ++i) {
            BootDiag131::Sample sample;
            sample.configRc = esp_flash_get_size(nullptr, &sample.configured);
            sample.physicalRc = esp_flash_get_physical_size(nullptr, &sample.physical);
            sample.idRc = esp_flash_read_id(nullptr, &sample.jedec);
            flashReport.add(sample);
            if (i == 0) {
                flashConfigured = sample.configured;
                flashPhysical = sample.physical;
                flashJedec = sample.jedec;
                Serial.printf("[BOOT52] configured=%lu physical=%lu expected=16777216 rc_config=%d rc_physical=%d\n",
                (unsigned long)flashConfigured, (unsigned long)flashPhysical, sample.configRc, sample.physicalRc);
                Serial.printf("[BOOT12] reset=%d JEDEC=%06lX rc=%d size_match=%u\n", int(esp_reset_reason()),
                (unsigned long)flashJedec, sample.idRc, unsigned(sample.matches()));
            }
            Serial.printf("[BOOT131] sample=%u cfg=%lu physical=%lu JEDEC=%06lX rc=%d/%d/%d\n",
            i + 1, (unsigned long)sample.configured, (unsigned long)sample.physical,
            (unsigned long)sample.jedec, sample.configRc, sample.physicalRc, sample.idRc);
            if (i < 2) delay(20);
        }
        Serial.printf("[BOOT131] flash=%s invalid=%u mismatch=%u changed=%u reset=%d\n",
        flashReport.status(), flashReport.invalid, flashReport.mismatch, flashReport.changed, int(esp_reset_reason()));
    }
    void bootStage131(const char* stage) {
        Serial.printf("[BOOT131] stage=%s ms=%lu\n", stage, (unsigned long)millis());
    }
    bool entryKnown=false, entryAsmMap41=false;
    unsigned entryPC=0;
    int editKind=-1;
    unsigned editTarget=0;
    char editDigits[9]{
    };
    bool replayConfirm=false;
    bool debugCompare=false;
    uint32_t priorRegs[20]{
    };
    unsigned disRows[6]{
    };
    bool disFollow=true;
    unsigned disAddress=0, tracePage=0, watchSlot=0;
    unsigned beforeMemAddress=0;
    int beforeMem[64]{
    };

    bool en=false, powerOn=false, ready=false, dirty=true, wifiBoot=false, radio=false, webUp=false, keyboard=true, symbols=false, calibrating=false, pressed=false, touchCanceled=false, ppa=false;
    // Worker never calls UI, storage, display, Serial or network APIs.
    // Machine.c is not reentrant: every worker slice is protected by the same
    // mutex as reset, debugger, RX/TX, memory, web and TFT transactions.
    void cpuSlice139(uint32_t elapsedUs) {
        if (!powerOn || !ready || TapeAudio9::playing || mex_is_stopped()) return;
        const uint32_t started=micros();
        if (mex_run(CpuTask139::budget(elapsedUs)) < 0) {
            cpuFault139=true;
            qualification14.runError();
        }
        resources.cpu.add(micros()-started);
        ++cpuSlices139;
        if (mex_is_stopped()) ++cpuStopEpoch139;
    }
#if MEX_CPU_DUAL_CORE
    void cpuWorker139(void*) {
        uint32_t previous=micros(), lastStackSample=0;
        for (;;) {
            {
                const uint32_t before=micros();
                CpuTask139::Guard slice(cpu139);
                const uint32_t now=micros(), elapsed=now-previous;
                previous=now;
                cpuActualCore139=xPortGetCoreID();
                qualification14.worker(before,now,cpuActualCore139,cpu139.targetCore());
                cpuSlice139(elapsed);
                // High water mark scans the stack; do not sample on every slice.
                if (qualification14.workerWait.count==1u || uint32_t(now-lastStackSample)>=1000000u) {
                    cpuStack139=uxTaskGetStackHighWaterMark(nullptr);
                    lastStackSample=now;
                }
            }
            vTaskDelay(1);
        }
    }
#else
    void cpuWorker139(void*) {
    }
#endif
    void powerTrace(const char* phase) {
        Serial.printf("[POWER52] %s ms=%lu view=%s cpu=%s\n",phase,
        (unsigned long)millis(),viewId(view),!ready?"NA":mex_is_stopped()?"STOP":"RUN");
    }
    int menu=0, slide=0, slideSide=0, termOffset=0, fileCategory=2, fileSkip=0, selected=-1;
    unsigned mem=0x1400;
    uint32_t touchStartAt=0;
    uint32_t lastDraw=0,lastCPU=0,lastRate=0, doubleAt=0, offAt=0;
    int doubleRow=-1;
    uint64_t cyclesAt=0, rate=0;
    TouchMath::Point start{
    }, raw{
    }, calibrationPoints[5];
    TouchMath::Calibration cal;
    int calIndex=0;
    Power44Sequence seq;
    Preferences pref;
    TerminalScreen terminal;
    WebServer web(80);
    char message[160]="SD SAFE", programName[80]="TUTOR";
    char input[120]{
    };
    unsigned inputLen=0;
    SafeSD::Entry entries[7];
    unsigned entryCount=0;
    unsigned editorPicker38=0;
    bool pendingOpen38=false;
    enum class DraftAction55 {
        None, NewAsm, NewBasic, ExampleBasic, OpenBasic, LegacyBasic };
    static DraftAction55 draftAction55=DraftAction55::None;
    static char draftNewName55[80]{
    };
    static unsigned draftExample55=0;
    void finishDraft55();
    void cancelDraft55(){
        draftAction55=DraftAction55::None;
        draftNewName55[0]=0;
    }

    uint32_t pendingFileRev38=0;
    char pendingOpenPath38[FileBrowser7::PathSize]{
    };
    void saveBeforeOpen38();
    void finishOpen38();
    char pickerRoot38[FileBrowser7::PathSize]{
    };
    void openEditorFiles38(bool basic,bool examples);
    char fileFolder[FileBrowser7::PathSize]="/MEX68K/s19";
    char sourceSDPath[FileBrowser7::PathSize]{
    };
    FileSort132::Mode fileSort132 = FileSort132::Name;
    unsigned fileFilter16=0;// 0 all, then ASM/BASIC/S19/WAV/TXT. Directories always visible.
    const char* fileFilterLabel16(){
        static const char* labels[]={
            "ALL","ASM","BAS","OBJ","WAV","TXT"
        };
        return labels[fileFilter16];
    }
    bool fileAccept16(const SafeSD::Entry& e){
        if(!fileFilter16||e.directory)return true;
        static const FileBrowser7::Kind kinds[]={
            FileBrowser7::Other,FileBrowser7::Asm,FileBrowser7::Basic,FileBrowser7::S19,FileBrowser7::Wav,FileBrowser7::Text
        };
        const auto kind=FileBrowser7::kind(e.name);
        return kind==kinds[fileFilter16]||(fileFilter16==3&&kind==FileBrowser7::Bin);
    }
    bool fileSortFallback132 = false;
    unsigned fileTotal132 = 0;
    struct FileCatalogues1321 {
        FileShortcuts1321::List lists[3];// favorites, recent, search
    };
    FileCatalogues1321* fileCatalogues1321 = nullptr;
    unsigned fileMode1321 = 0;// 0 folder, 1 favorites, 2 recent, 3 search
    bool searchPartial1321 = false;
    char searchQuery1321[65]{
    };
    bool ensureCatalogues1321() {
        if (fileCatalogues1321) return true;
        void* p = heap_caps_malloc(sizeof(FileCatalogues1321), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!p) return false;
        fileCatalogues1321 = new(p) FileCatalogues1321{
        };
        return true;
    }
    bool fileMore=false;
    uint32_t fileRevision=0, fileTapAt=0;
    // bind a TFT confirmation to the selected file and source revisions.
    static uint32_t replaceFileRevision56=0, replaceAsmRevision56=0, replaceBasicRevision56=0;
    static int replaceIndex56=-1;
    static unsigned basicRevision56();
    // Visible branch: root, ancestors and subfolders of the current page. No recursive SD scan on redraw.
    constexpr unsigned FileTree16Limit=128;
    char (*fileTreeCache16)[FileBrowser7::PathSize]=nullptr;
    char fileTree[7][FileBrowser7::PathSize]{
    };
    unsigned fileTreeCount=0, fileTreeTop16=0, fileTreeTotal16=0;
    bool fileTreeLimited16=false;
    char fileTreeFolder16[FileBrowser7::PathSize]{
    };
    char *textBuffer=nullptr;
    uint8_t *srecData=nullptr,*seen=nullptr;
    FreeTextEditor* freeEditor=nullptr;
    bool freeMode=true,freeInitialized=false;
    unsigned freeZoomSetting=2;
    MexAsmResult freeResult{
    };
    Workspace141::Pending workspace141;
    uint8_t* workspaceBuffer141=nullptr;
    uint32_t lastFlashWrite141=0;
    StudioStore42 studioStore;
    StudioDraft42::Free* studioRecord=nullptr;
    uint32_t studioObserved=0,studioSaved=0,studioChangedAt=0,studioAttemptAt=0;
#include "Workflow32.h"
#include "TextHistory43.h"
    static TextHistory43<sizeof input> termUndo43;
#include "LoadedSource33.h"
    static LoadedSource33* loadedSource33=nullptr;
    // sparse installed image ranges, independent of the editor and S19 work buffers.
    static uint8_t* objectMask52=nullptr;
    static unsigned objectSpan52=0, objectEntry52=0;
    static uint32_t objectGeneration52=0;
    static bool loadObject52(const uint8_t* data,const uint8_t* mask,unsigned span,unsigned entry){
        if(!data||!mask||span>MEX_ASM_RAM)return false;
        if(!objectMask52){
            objectMask52=static_cast<uint8_t*>(heap_caps_malloc(MEX_ASM_MASK,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
            if(!objectMask52)return false;
        }
        if(!mex_load_srecord(data,mask,span,entry))return false;
        memset(objectMask52,0,MEX_ASM_MASK);
        memcpy(objectMask52,mask,(span+7u)/8u);
        objectSpan52=span;
        objectEntry52=entry;
        objectGeneration52=mex_image_generation52();
        return true;
    }
    static bool objectKnown52(){
        return objectMask52&&objectSpan52&&objectGeneration52==mex_image_generation52();
    }
    static bool objectContains52(unsigned offset){
        return offset<objectSpan52&&(objectMask52[offset>>3]&(1u<<(offset&7u)));
    }
    static uint16_t* sourceMap=nullptr;// 16 KiB, CPU-only PSRAM.
    bool loadedMapValid=false;
    Workflow32::Assembly asm32;
    // Profile applies to the current ASM draft only. A new source starts modern;
    // an explicitly classified SD path can select the historical route.
    static unsigned asmProfile42=0;// 0 native, 1 TUTOR, 2 resident (unavailable)
    static unsigned processChoice42=1;// 0 TUTOR, 1 native, 2 resident
    static const char* asmProfileName42(){
        return asmProfile42==1?"TUTOR":asmProfile42==2?"Resident":"ClownAssembler";
    }
    static void selectAsmProfile42(unsigned profile){
        if(profile>2||asmProfile42==profile)return;
        asmProfile42=profile;
        asm32.assembled(false);
        freeResult={
        };
    }
    static unsigned profileForPath42(const char* path){
        const char* prefixes[]={
            "/MEX68K/asm/tutor/","/MEX68K/asm/resident/","/MEX68K/examples/asm/tutor/","/MEX68K/examples/asm/resident/"
        };
        for(unsigned i=0;i<4;++i)if(!strncasecmp(path,prefixes[i],strlen(prefixes[i])))return 1+i%2;
        return 0;
    }
    char basicName32[80]="PROGRAM.BAS";
    char basicPath32[FileBrowser7::PathSize]{
    };
    bool ramUncertain32=true;
    char basicLoadedName32[80]{
    };
    unsigned basicLoadedRevision32=0;
    bool basicLoadedKnown32=false;
    static char lastVerified43[80]{
    };
    void forgetRam32() {
        if(!ramUncertain32)snprintf(lastVerified43,sizeof lastVerified43,"%s",basicLoadedKnown32?basicLoadedName32:programName);
        asm32.forget();
        basicLoadedKnown32=false;
        ramUncertain32=true;
        loadedMapValid=false;
    }

    void openFreeEditor();
    bool freeBuild(bool load, bool enterDebug=true);
    void freeReveal();
    void freeChanged(bool ok);
    unsigned freePCLine();
    unsigned freeAddressLine(unsigned pc);
    unsigned loadedPCLine33();
    void openLoadedSource33(unsigned l);
    bool ensureFreeEditor(){
        if(freeEditor)return true;
        void* p=heap_caps_malloc(sizeof(FreeTextEditor),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if(!p)return false;
        freeEditor=new(p) FreeTextEditor();
        freeEditor->zoom=freeZoomSetting;
        freeEditor->assign("    ORG $1400\n","PROGRAM.ASM");
        freeInitialized=true;
        return true;
    }
    bool activeDraft(){
        return freeEditor&&freeEditor->length()!=0;
    }
    bool importFree(const char* s,const char* name){
        if(!FreeTextEditor::valid(s)||!ensureFreeEditor()||!freeEditor->assign(s,name))return false;
        freeInitialized=freeMode=true;
        freeResult={
        };
        asm32.edited();
        asmProfile42=0;
        sourceSDPath[0]=0;
        return true;
    }

    const char* specialRegs[]={
        "PC","SR","USP","SSP"
    };
    const char* categories[]={
        "ASM","BASIC","S19","WAV","SD /"
    };
    const char* folders[]={
        "/MEX68K/asm","/MEX68K/basic","/MEX68K/s19","/MEX68K/tapes","/MEX68K"
    };
    const char* tr(const char*fr,const char*eng){
        return en?eng:fr;
    }
    static uint32_t noticeAt462=0;
    void notice(const char*s){
        noticeAt462=millis();
        snprintf(message,sizeof message,"%s",s);
        Serial.println(message);
        dirty=true;
    }
    void title(int x,int y,const char*s,uint16_t c=white){
        texte(x,y,s,POLICE_22,c);
    }
    void button(int x,int y,int w,int h,const char*s,uint16_t c=blue){
        rect_arrondi(x,y,w,h,7,ActionColors::color(s,c));
        TypeUI::label(x,y,w,h,s,white,POLICE_22);
    }
    void iconButton40(int x,int y,int w,int h,const char* s,Icons40::Symbol icon,uint16_t color,bool left=false){
        rect_arrondi(x,y,w,h,7,color);
        const auto& f=TypeUI::best(s,w-46,h-4,POLICE_22);
        int tx=left?x+43:x+(w-27-gfx::largeur_texte(s,f))/2+27;
        Icons40::draw(icon,left?x+12:tx-29,y+(h-21)/2,white);
        TypeUI::bounded(tx,y+(h-gfx::hauteur(f))/2,x+w-tx-8,s,white,f);
    }
    // Log only state changes and periodic snapshots; never log every frame.
    void resourceReport(const char* reason) {
        const auto& d=resources;
        Serial.printf("[GFX131] alive_ms=%lu lcd_ready=%u fault=%s dma_done=%lu ppa_boot=%u ppa_active=%u ppa_fail=%lu bl_fail=%lu flash=%s\n",
        (unsigned long)millis(), unsigned(Display::ready()), Display::faultReason(),
        (unsigned long)Display::dmaCompletions(), unsigned(ppaBootQualified), unsigned(ppa && Display::ppaAvailable()),
        (unsigned long)Display::ppaFailures(), (unsigned long)Display::backlightFailures(), flashReport.status());
        Serial.printf("[LCD52] scan=%s count=%lu power=%u\n",Display::scanEventSource(),(unsigned long)Display::scanEvents(),unsigned(powerOn));
        Serial.printf("[GFX12] partial=%lu pixels_last=%lu defer_polls=%lu sync_fail=%lu sd_mount_us=%lu wifi_init_us=%lu\n",
        (unsigned long)Display::partialFrames(), (unsigned long)Display::lastRotatedPixels(),
        (unsigned long)Display::deferredPolls(), (unsigned long)Display::synchronizationFailures(),
        (unsigned long)sdMountUs, (unsigned long)wifiInitUs);
        Serial.printf("\n[RES43] %s ms=%lu view=%s cpu=%s sent=%lu skip=%lu fail=%lu transitions=%lu\n",
        reason,(unsigned long)millis(),viewId(view),!ready?"NA":mex_is_stopped()?"STOP":"RUN",
        (unsigned long)d.sent,(unsigned long)d.skipped,(unsigned long)d.failed,(unsigned long)d.transitions);
        Serial.printf("[RES43] heap internal=%lu min=%lu largest=%lu dmaInternal=%lu dmaLargest=%lu psram=%lu psramMin=%lu psramLargest=%lu psramDMA=%lu dmaPsramLargest=%lu\n",
        (unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
        (unsigned long)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
        (unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT),
        (unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA),
        (unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA),
        (unsigned long)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
        (unsigned long)heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM),
        (unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM),
        (unsigned long)heap_caps_get_free_size(MALLOC_CAP_SPIRAM|MALLOC_CAP_DMA),
        (unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM|MALLOC_CAP_DMA));
        Serial.printf("[RES43] peak_us draw=%lu rot=%lu dmaWait=%lu cpu=%lu web=%lu flash=%lu loop=%lu flashOps=%lu flashFail=%lu\n",
        (unsigned long)d.draw.peak,(unsigned long)d.rotation.peak,(unsigned long)d.transfer.peak,
        (unsigned long)d.cpu.peak,(unsigned long)d.web.peak,(unsigned long)d.flash.peak,
        (unsigned long)d.loop.peak,(unsigned long)d.flash.count,(unsigned long)d.flashFailed);
        Serial.printf("[CORE139] mode=%s ui=%d target=%d actual=%d slices=%lu stack_hwm=%lu\n",
        cpu139.active()?"DUAL":"SINGLE", cpu139.uiCore(),cpu139.targetCore(),cpuActualCore139,
        (unsigned long)cpuSlices139,(unsigned long)cpuStack139);
        Serial.printf("[QUAL14] uptime_ms=%lu start=%s affinity=%s affinity_errors=%lu run_errors=%lu ui_wait_peak_us=%lu worker_wait_peak_us=%lu worker_period_peak_us=%lu worker_samples=%lu\n",
        (unsigned long)millis(),cpu139.status(),qualification14.affinity(cpu139.active()),
        (unsigned long)qualification14.affinityErrors,(unsigned long)qualification14.runErrors,
        (unsigned long)qualification14.uiWait.peak,(unsigned long)qualification14.workerWait.peak,
        (unsigned long)qualification14.workerPeriod.peak,(unsigned long)qualification14.workerWait.count);
        Serial.printf("[WORK141] mounted=%u pending=%u failed=%u restored=%u\n", unsigned(studioStore.mounted),workspace141.mask,workspace141.failed,workspace141.restored);
        Serial.printf("[PERF138] period_last=%lu period_peak=%lu periods_ge100ms=%lu touch_peak=%lu audio_peak=%lu serial_tx_peak=%lu serial_rx_peak=%lu list_peak=%lu search_peak=%lu state_peak=%lu diag_ms=%u\n",
        (unsigned long)perf138.period.last, (unsigned long)perf138.period.peak,
        (unsigned long)perf138.periodsOver100ms, (unsigned long)perf138.touch.peak,
        (unsigned long)perf138.audio.peak, (unsigned long)perf138.serialTx.peak,
        (unsigned long)perf138.serialRx.peak, (unsigned long)perf138.fileList.peak,
        (unsigned long)perf138.search.peak, (unsigned long)perf138.state.peak,
        unsigned(MEX_DIAG_REFRESH_MS));
    }
    bool userProgramRunning() {
        return ready && entryKnown && !mex_is_stopped();
    }
    bool allowExplicitFlash(bool shutdown=false) {
        if (!TapeAudio9::playing && powerOn && !offAt && !seq.pending && !shutdown && FlashPolicy51::explicitWrite(view==DEBUG,userProgramRunning(),false)) return true;
        notice(tr("Flash : STOP puis quitter DEBUG", "Flash: STOP then leave DEBUG"));
        Serial.printf("[FLASH51] blocked explicit view=%s userRun=%u\n",viewId(view),unsigned(userProgramRunning()));
        return false;
    }
    static bool refreshAfterFlash29 = false;
    bool tracedSave(unsigned key,const void* ptr,size_t n,bool shutdown=false) {
        if (key < 17) {
            notice(tr("Ancienne Flash en lecture seule","Legacy Flash read only"));
            return false;
        }
        if(TapeAudio9::playing){
            notice(tr("Arreter audio avant sauvegarde Flash","STOP audio before Flash save"));
            return false;
        }
        if (!allowExplicitFlash(shutdown)) return false;
        Serial.printf("[FLASH51] BEGIN ms=%lu view=%s cpu=%s key=%u bytes=%u shutdown=%u\n",
        (unsigned long)millis(),viewId(view),ready?(mex_is_stopped()?"STOP":"RUN"):"NA",key,unsigned(n),unsigned(shutdown));
        const uint32_t scanBefore=Display::scanEvents();
        const uint32_t dmaBefore=Display::dmaCompletions();
        const uint32_t syncBefore=Display::synchronizationFailures();
        const uint32_t t=micros();
        lastFlashWrite141=millis();
        const bool ok=studioStore.save(key,ptr,n);
        lastFlashWrite141=millis();
        const uint32_t elapsed=micros()-t;
        resources.flash.add(elapsed);
        if (!ok) ++resources.flashFailed;
        Serial.printf("\n[FLASH43] ms=%lu key=%u bytes=%u us=%lu ok=%u\n",
        (unsigned long)millis(),key,unsigned(n),(unsigned long)elapsed,unsigned(ok));
        const auto& report = studioStore.lastSave;
        if (report.attempted) {
            // Re-submit one complete frame after Flash, even if pixels are identical.
            // No backlight blanking, driver reset or register manipulation.
            refreshAfterFlash29 = true;
            dirty = true;
        }
        Serial.printf("[FLASH29] key=%u attempted=%u unchanged=%u verified=%u bytes=%u written=%u lookup_us=%lu open_us=%lu write_us=%lu flush_us=%lu close_us=%lu verify_us=%lu dma_delta=%lu sync_delta=%lu scan_source=%s scan_delta=%lu\n",
        key, unsigned(report.attempted), unsigned(report.unchanged), unsigned(report.verified),
        unsigned(report.requested), unsigned(report.written),
        (unsigned long)report.lookupUs, (unsigned long)report.openUs,
        (unsigned long)report.writeUs, (unsigned long)report.flushUs,
        (unsigned long)report.closeUs, (unsigned long)report.verifyUs,
        (unsigned long)(Display::dmaCompletions()-dmaBefore),
        (unsigned long)(Display::synchronizationFailures()-syncBefore),
        Display::scanEventSource(), (unsigned long)(Display::scanEvents()-scanBefore));
        if(key==0)Serial.printf("[DRAFT16] flash_us=%lu scan_delta=%lu lcd_fail=%lu sync_fail=%lu\n",(unsigned long)elapsed,(unsigned long)(Display::scanEvents()-scanBefore),(unsigned long)resources.failed,(unsigned long)Display::synchronizationFailures());
        return ok;
    }
    // An entry snapshot can contain the historical ACIA state; the live bridge is a UI session.
    extern bool basicSending;
    extern bool basicWaitTutor38;
    bool basicActive();
    // Shared TFT/Web guard: consult or assemble freely, but do not replace BASIC RAM.
    static bool protectBasic49() {
        if (!basicActive()) return false;
        notice(tr("BASIC en RAM : sauvegarder sur K7 puis revenir a TUTOR",
        "BASIC in RAM: save to tape then return to TUTOR"));
        return true;
    }
    bool replayEntry15(bool discardBasic=false) {
        if (!discardBasic&&protectBasic49()) return false;
        if (!ready || !entryKnown || !mex_entry_available() || basicSending || basicWaitTutor38 || TapeAudio9::playing) return false;
        mex_pause();
        const bool ok=mex_restart_entry();
        if (ok) {
            if(discardBasic)forgetRam32();
            mex_host_attach(0);
            port2Active15=false;
            debugCompare=false;
            disFollow=true;
            doubleRow=-1;
            mem=entryPC & 0xfffff0u;
            if(entryAsmMap41&&loadedSource33&&loadedSource33->intact([](unsigned a){return mex_peek(a);})){
                loadedMapValid=true;
                ramUncertain32=false;
                if(freeEditor&&!strcmp(programName,freeEditor->draft.name)&&!strcmp(loadedSource33->text,freeEditor->draft.text))asm32.installed();
                else asm32.forget();
            }
            cyclesAt=mex_cycles();
            lastRate=millis();
            rate=0;
            dirty=true;
        }
        return ok;
    }
    unsigned settingsPage18=0;
    static unsigned settingsFamily462=0;
    bool termResetPending18=false;
    uint32_t termResetAt18=0;
    bool pageGestures18=true;
    uint32_t lcdMarkCount18=0, lcdMarkAt18=0;
    static bool lastBasicEditor43=false;
    void resetBasicUi30();
    static void tape46Leave();
    static void tape46Enter();
    static void tape46External(const char* path);
    static void openTape46(bool basic,bool saving);
    extern bool termAscii;
    extern bool termControls31;
    static void clearSerialBasic54();
    void setView(View v){
        if(v!=view)clearSerialBasic54();
        if(v==TERM&&basicActive()){
            termAscii=false;
            termControls31=false;
        }
        const bool enteringTape=v==TAPE&&view!=TAPE;
        if(v!=TAPE&&view==TAPE)tape46Leave();
        if(v==ASM||v==BASIC)lastBasicEditor43=v==BASIC;
        if(v==PROCESS42&&v!=view)processChoice42=asmProfile42==0?1:asmProfile42==1?0:2;
        if(v!=view){
            cancelDraft55();
            pendingOpen38=false;
            message[0]=0;
            if(v==FILES){
                fileFilter16=0;
                fileSkip=0;
            }
        }
        if(v!=FILES && editorPicker38){
            editorPicker38=0;
            fileFilter16=0;
            fileSkip=0;
        }
        if(v!=view)resetBasicUi30();
        if(v!=DEBUG)checkpointCancel19();
        if(v!=TERM)port2Close15();
        if(v!=TAPE&&TapeAudio9::playing)TapeAudio9::stop();
        if(v==ASM&&!ensureFreeEditor()){
            notice(tr("Memoire PSRAM insuffisante pour editeur","PSRAM editor allocation failed"));
            return;
        }
        if (v!=view) {
            lessonConfirm17=false;
            checkpointConfirm17=false;
            settingsPage18=0;
            settingsFamily462=0;
            termResetPending18=false;
            tapeConfirm9=0;
            ++resources.transitions;
            viewChangedAt=millis();
            firstFrameAfterView=true;
            Serial.printf("\n[VIEW43] ms=%lu %s -> %s\n",(unsigned long)viewChangedAt,viewId(view),viewId(v));
        }
        if(v==DEBUG){
            if(mem>MemoryExplorer52::LastPage)mem=MemoryExplorer52::LastPage;
            disFollow=true;
            tracePage=0;
            if(ready&&mex_is_stopped()&&mex_trace_capacity()<128)mex_trace_resize(128);
        }
        if(v==MEM){
            if(mem>memExplorer.last||mem+memExplorer.pageBytes()-1<memExplorer.first)memExplorer.reveal(mem);
            mem=memExplorer.clamp(mem);
        }
        view=v;
        menu=0;
        editKind=-1;
        replayConfirm=false;
        doubleRow=-1;
        dirty=true;
        if(enteringTape)tape46Enter();
    }
    void fileTreeWindow16() {
        fileTreeCount=0;
        if(!fileTreeCache16)return;
        const unsigned maxTop=fileTreeTotal16>7?fileTreeTotal16-7:0;
        fileTreeTop16=min(fileTreeTop16,maxTop);
        for(unsigned i=fileTreeTop16;i<fileTreeTotal16&&fileTreeCount<7;++i)
        snprintf(fileTree[fileTreeCount++],FileBrowser7::PathSize,"%s",fileTreeCache16[i]);
    }
    // expand ancestors of the active folder, leave their siblings collapsed.
    // Seed the active branch so missing/inaccessible directories never hide it.
    void refreshFileTree() {
        const bool changed=strcmp(fileTreeFolder16,fileFolder)!=0;
        if(changed)fileTreeTop16=0;
        snprintf(fileTreeFolder16,sizeof fileTreeFolder16,"%s",fileFolder);
        fileTreeCount=fileTreeTotal16=0;
        fileTreeLimited16=false;
        if(!SafeSD::mounted)return;
        if(!fileTreeCache16)fileTreeCache16=static_cast<char (*)[FileBrowser7::PathSize]>(heap_caps_malloc(FileTree16Limit*FileBrowser7::PathSize,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
        if(!fileTreeCache16){
            fileTreeLimited16=true;
            return;
        }
        auto add=[&](const char* path){
            if(fileTreeTotal16>=FileTree16Limit){
                fileTreeLimited16=true;
                return;
            }
            snprintf(fileTreeCache16[fileTreeTotal16++],FileBrowser7::PathSize,"%s",path);
        };
        add("/MEX68K");
        if(FileOps143::projectPath(fileFolder)&&strcmp(fileFolder,"/MEX68K")){
            char branch[FileBrowser7::PathSize]{
            };
            snprintf(branch,sizeof branch,"%s",fileFolder);
            for(char* q=branch+8;*q;++q)if(*q=='/'){
                *q=0;
                add(branch);
                *q='/';
            }
            add(fileFolder);
        }
        constexpr unsigned ScanLimit=128;
        auto* batch=static_cast<SafeSD::Entry*>(heap_caps_malloc(sizeof(SafeSD::Entry)*ScanLimit,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
        if(batch){
            for(unsigned i=0;i<ScanLimit;++i)new(batch+i) SafeSD::Entry{
            };
            // Scan only the pre-seeded active branch; no recursive walk of siblings.
            const unsigned ancestors=fileTreeTotal16;
            for(unsigned parent=0;parent<ancestors && parent<13;++parent){
                // Ancestors stay at the start until the final sort.
                const char* path=fileTreeCache16[parent];
                bool complete=false;
                const unsigned n=SafeSD::list(path,batch,ScanLimit,0,true,&complete);
                if(!complete)fileTreeLimited16=true;
                for(unsigned i=0;i<n;++i)if(batch[i].directory){
                    char child[FileBrowser7::PathSize];
                    if(!FileBrowser7::join(path,batch[i].name,child,sizeof child)){
                        fileTreeLimited16=true;
                        continue;
                    }
                    bool exists=false;
                    for(unsigned j=0;j<fileTreeTotal16;++j)if(!strcmp(child,fileTreeCache16[j])){
                        exists=true;
                        break;
                    }
                    if(!exists)add(child);
                }
            }
            if(ancestors>13)fileTreeLimited16=true;
            heap_caps_free(batch);
        }
        else fileTreeLimited16=true;
        // Sort by complete path (case-insensitive FAT), in-place, without extra PSRAM.
        for(unsigned i=1;i<fileTreeTotal16;++i){
            char path[FileBrowser7::PathSize];
            memcpy(path,fileTreeCache16[i],sizeof path);
            unsigned j=i;
            while(j&&strcasecmp(fileTreeCache16[j-1],path)>0){
                memcpy(fileTreeCache16[j],fileTreeCache16[j-1],sizeof path);
                --j;
            }
            memcpy(fileTreeCache16[j],path,sizeof path);
        }
        if(changed)for(unsigned i=0;i<fileTreeTotal16;++i)if(!strcmp(fileTreeCache16[i],fileFolder)){
            if(i>=7)fileTreeTop16=i-6;
            break;
        }
        fileTreeWindow16();
    }
    void scrollTree16(int delta) {
        if(fileMode1321 || !SafeSD::mounted)return;
        const int limit=int(fileTreeTotal16>7?fileTreeTotal16-7:0);
        const unsigned top=unsigned(max(0,min(limit,int(fileTreeTop16)+delta)));
        if(top==fileTreeTop16)return;
        fileTreeTop16=top;
        fileTreeWindow16();
        ++fileRevision;
        fileTapAt=0;
        dirty=true;
    }
    void listFiles(bool refreshTree=true) {
        Perf138::Scope measure(perf138.fileList, perfClock138);
        fileSortFallback132 = false;
        fileTotal132 = 0;
        if(!SafeSD::mounted){
            fileTreeTotal16=fileTreeTop16=0;
            fileTreeLimited16=false;
            entryCount=fileTreeCount=0;
            selected=-1;
            fileMore=false;
            fileTapAt=0;
            ++fileRevision;
            dirty=true;
            return;
        }
        if (fileMode1321) {
            const auto* list = fileCatalogues1321 ? &fileCatalogues1321->lists[fileMode1321-1] : nullptr;
            fileTotal132 = list ? list->count : 0;
            if (unsigned(fileSkip) >= fileTotal132) fileSkip = fileTotal132 ? int((fileTotal132-1)/6*6) : 0;
            entryCount = std::min(6u, fileTotal132-unsigned(fileSkip));
            for (unsigned i=0; i<entryCount; ++i) {
                const auto& item = list->items[fileSkip+i];
                entries[i] = SafeSD::Entry{
                };
                snprintf(entries[i].name, sizeof entries[i].name, "%s", strrchr(item.path,'/')+1);
                entries[i].bytes = item.bytes;
            }
            fileMore = unsigned(fileSkip)+entryCount < fileTotal132;
            selected=-1;
            fileTapAt=0;
            ++fileRevision;
            fileTreeCount=0;
            dirty=true;
            return;
        }
        bool sorted = false;
        if (fileSort132 != FileSort132::Original || fileFilter16) {
            // Temporary PSRAM only. Never allocate in the DMA/internal heap or scan on redraw.
            constexpr unsigned cap = FileSort132::Limit + 1;
            void* storage = heap_caps_malloc(sizeof(SafeSD::Entry) * cap, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
            if (storage) {
                auto* index = static_cast<SafeSD::Entry*>(storage);
                for (unsigned i=0; i<cap; ++i) new(index+i) SafeSD::Entry{
                };
                bool complete = false;
                unsigned count = SafeSD::list(fileFolder,index,cap,0,true,&complete);
                if (complete && count <= FileSort132::Limit) {
                    if(fileFilter16){
                        unsigned kept=0;
                        for(unsigned i=0;i<count;++i)if(fileAccept16(index[i]))index[kept++]=index[i];
                        count=kept;
                    }
                    FileSort132::sort(index,count,fileSort132);
                    fileTotal132 = count;
                    if (unsigned(fileSkip) >= count) fileSkip = count ? int((count-1)/6*6) : 0;
                    entryCount = std::min(6u,count-unsigned(fileSkip));
                    for (unsigned i=0; i<entryCount; ++i) entries[i] = index[fileSkip+i];
                    fileMore = unsigned(fileSkip)+entryCount < count;
                    sorted = true;
                }
                heap_caps_free(storage);// Entry is trivially destructible.
            }
            if (!sorted) {
                fileSortFallback132 = true;
                if(fileFilter16&&editorPicker38){
                    entryCount=0;
                    fileMore=false;
                    selected=-1;
                    fileTreeCount=0;
                    ++fileRevision;
                    dirty=true;
                    notice(tr("Dossier trop grand ou erreur SD","Directory too large or SD error"));
                    return;
                }
                if(fileFilter16){
                    fileFilter16=0;
                    fileSkip=0;
                    notice(tr("Filtre indisponible : dossier trop grand ou erreur SD","Filter unavailable: directory too large or SD error"));
                }
            }
        }
        if (!sorted) {
            const unsigned found = SafeSD::list(fileFolder,entries,7,fileSkip,true);
            fileMore = found>6;
            entryCount = std::min(6u,found);
        }
        selected=-1;
        fileTapAt=0;
        ++fileRevision;
        if(editorPicker38)fileTreeCount=0;
        else if(refreshTree)refreshFileTree();
        dirty=true;
        Serial.printf("[FILES7] list page=%d count=%u more=%u\n",fileSkip/6+1,entryCount,unsigned(fileMore));
    }
    void fileSetSort132(unsigned mode) {
        if (mode > FileSort132::Size || fileMode1321) return;
        fileSort132 = static_cast<FileSort132::Mode>(mode);
        fileSkip = 0;
        listFiles();
    }
    void cycleFileFilter16(){
        if(fileMode1321){
            fileMode1321=0;
            fileSkip=0;
            listFiles();
            return;
        }
        fileFilter16=(fileFilter16+1)%6;
        fileSkip=0;
        listFiles();
    }
    void fileRoot(unsigned category) {
        editorPicker38=0;
        if(category>4)return;
        fileMode1321=0;
        fileCategory=category;
        fileSkip=0;
        fileFilter16=0;
        snprintf(fileFolder,sizeof fileFolder,"%s",folders[category]);
        listFiles();
    }
    void openEditorFiles38(bool basic,bool examples) {
        setView(FILES);
        editorPicker38=basic?2:1;
        fileCategory=basic?1:0;
        fileMode1321=0;
        fileSkip=0;
        fileFilter16=basic?2:1;
        snprintf(pickerRoot38,sizeof pickerRoot38,"%s",examples?(basic?"/MEX68K/examples/basic":"/MEX68K/examples/asm"):(basic?"/MEX68K/basic":"/MEX68K/asm"));
        snprintf(fileFolder,sizeof fileFolder,"%s",pickerRoot38);
        listFiles(false);
    }
    void fileTreeGo(unsigned i) {
        if(editorPicker38||fileMode1321 || i>=fileTreeCount)return;
        snprintf(fileFolder,sizeof fileFolder,"%s",fileTree[i]);
        fileCategory=4;
        fileSkip=0;
        fileFilter16=0;
        listFiles();
    }
    void fileParent() {
        if(editorPicker38){
            const size_t n=strlen(pickerRoot38);
            if(strncmp(fileFolder,pickerRoot38,n)||fileFolder[n]!='/')return;
        }
        if(fileMode1321){
            fileMode1321=0;
            fileSkip=0;
            listFiles();
            return;
        }
        if(strcmp(fileFolder,"/MEX68K") && FileBrowser7::parent(fileFolder)){
            fileCategory=4;
            fileSkip=0;
            if(!editorPicker38)fileFilter16=0;
            listFiles();
        }
    }
    void filePage(bool next) {
        if(next){
            if(!fileMore)return;
            fileSkip+=6;
        }
        else{
            if(!fileSkip)return;
            fileSkip=max(0,fileSkip-6);
        }
        listFiles(false);
    }
    void fileScroll16(int delta){
        if(!delta)return;
        if(delta>0&&!fileMore)return;
        const int next=max(0,fileSkip+max(-6,min(6,delta)));
        if(next==fileSkip)return;
        fileSkip=next;
        listFiles(false);
    }
    bool filePath(unsigned i,char* path) {
        if(i>=entryCount) return false;
        if(fileMode1321) {
            if(!fileCatalogues1321 || unsigned(fileSkip)+i>=fileCatalogues1321->lists[fileMode1321-1].count) return false;
            snprintf(path,FileBrowser7::PathSize,"%s",fileCatalogues1321->lists[fileMode1321-1].items[fileSkip+i].path);
            return FileOps143::projectPath(path);
        }
        return FileBrowser7::join(fileFolder,entries[i].name,path,FileBrowser7::PathSize)&&FileOps143::projectPath(path);
    }
    void fileModeGo1321(unsigned mode) {
        if(editorPicker38)return;
        if(mode>3) return;
        fileMode1321=mode;
        fileSkip=0;
        listFiles();
    }
    bool fileFavorite1321(unsigned i) {
        char path[FileBrowser7::PathSize];
        if(i>=entryCount || entries[i].directory || !filePath(i,path) || !Workspace141::pathValid(path) || !ensureCatalogues1321()) return false;
        auto& fav=fileCatalogues1321->lists[0];
        const int old=fav.find(path);
        if(old>=0) {
            fav.remove(unsigned(old));
            notice(tr("Favori retire","Favorite removed"));
        }
        else if(!fav.push(path,entries[i].bytes,false)) {
            notice(tr("Favoris pleins (12)","Favorites full (12)"));
            return false;
        }
        else notice(tr("Favori ajoute","Favorite added"));
        workspace141.mark(0,millis());
        if(fileMode1321==1) listFiles();
        return true;
    }
    void fileRecent1321(const char* path,uint64_t bytes) {
        if (!Workspace141::pathValid(path) || !ensureCatalogues1321()) return;
        auto& list=fileCatalogues1321->lists[1];
        if(list.count && !strcmp(list.items[0].path,path) && list.items[0].bytes==bytes) return;
        if(list.push(path,bytes,true)) workspace141.mark(1,millis());
    }
    extern bool basicSending;
    bool fileSearch1321(const char* query) {
        Perf138::Scope measure(perf138.search, perfClock138);
        // Explicit, bounded read-only search. No polling, no concurrent audio or emulated RUN.
        if(!query || !*query || strlen(query)>64 || !FileBrowser7::printable(query,strlen(query)) ||
        !SafeSD::mounted || TapeAudio9::playing || basicSending || (ready&&!mex_is_stopped()) || !ensureCatalogues1321()) {
            notice(tr("Recherche: STOP CPU/audio, SD et texte requis","Search: STOP CPU/audio, SD and text required"));
            return false;
        }
        struct Work {
            char folders[16][FileBrowser7::PathSize];
            SafeSD::Entry rows[33];
        };
        void* p=heap_caps_malloc(sizeof(Work),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if(!p) {
            notice(tr("Recherche : PSRAM indisponible","Search: PSRAM unavailable"));
            return false;
        }
        auto* w=new(p) Work{
        };
        snprintf(w->folders[0],sizeof w->folders[0],"%s",fileFolder);
        auto& results=fileCatalogues1321->lists[2];
        results.count=0;
        snprintf(searchQuery1321,sizeof searchQuery1321,"%s",query);
        searchPartial1321=false;
        unsigned queued=1;
        const uint32_t started=millis();
        for(unsigned d=0;d<queued;++d) {
            if(uint32_t(millis()-started)>=750u) {
                searchPartial1321=true;
                break;
            }
            bool complete=false;
            const unsigned n=SafeSD::list(w->folders[d],w->rows,33,0,true,&complete);
            if(!complete || n>32) searchPartial1321=true;
            for(unsigned i=0;i<std::min(32u,n);++i) {
                const auto& row=w->rows[i];
                char path[FileBrowser7::PathSize];
                if(!FileBrowser7::join(w->folders[d],row.name,path,sizeof path)) {
                    searchPartial1321=true;
                    continue;
                }
                if(row.directory) {
                    if(queued<16) snprintf(w->folders[queued++],FileBrowser7::PathSize,"%s",path);
                    else searchPartial1321=true;
                }
                else if(FileShortcuts1321::matches(row.name,query)) {
                    if(!results.push(path,row.bytes,false)) searchPartial1321=true;
                }
            }
            if(results.count==FileShortcuts1321::Limit) {
                searchPartial1321=true;
                break;
            }
        }
        heap_caps_free(p);
        fileModeGo1321(3);
        notice(searchPartial1321?tr("Recherche partielle (limites SD)","Partial search (SD limits)"):tr("Recherche terminee","Search complete"));
        return true;
    }
    bool fileEnter(unsigned i) {
        char path[FileBrowser7::PathSize];
        if(i>=entryCount||!entries[i].directory||!filePath(i,path))return false;
        if(editorPicker38&&(strncmp(path,pickerRoot38,strlen(pickerRoot38))||path[strlen(pickerRoot38)]!='/'))return false;
        memcpy(fileFolder,path,strlen(path)+1);
        fileSkip=0;
        if(!editorPicker38)fileFilter16=0;
        listFiles();
        return true;
    }
    FileBrowser7::Kind selectedKind(){
        return selected>=0&&unsigned(selected)<entryCount&&!entries[selected].directory?FileBrowser7::kind(entries[selected].name):FileBrowser7::Other;
    }

    // create-new only, scoped to source directories; never delete a failed destination.
#include "SafeSource1322.h"
    static unsigned saveStage43=0;
    static uint32_t saveDoneAt43=0;
    static bool localSave43=false;
    void draw();
    static void saveProgress43(unsigned stage){
        saveStage43=stage;
        dirty=true;
        if(stage==100||stage==101)saveDoneAt43=millis();
    }
    bool sdGuard1322() {
        return powerOn && SafeSD::mounted && !TapeAudio9::playing && !basicSending && !basicWaitTutor38 &&
        (!ready || mex_is_stopped()) && textBuffer;
    }
    bool saveVerified1322(bool basic,const char* name,const char* data,size_t n,const char* folder=nullptr,bool recover=false) {
        char path[FileBrowser7::PathSize];
        if(!sdGuard1322() || !data || !n || n>SafeSource1322::MaxBytes ||
        !(folder?FileOps143::sourceDestination(basic,folder,name,path,sizeof path):SafeSource1322::destination(basic,name,path,sizeof path)) || !FileBrowser7::printable(data,n)) {
            notice(tr("SD : nom/source invalide ou STOP requis","SD: invalid name/source or STOP required"));
            return false;
        }
        if(localSave43){
            saveProgress43(35);
            draw();
        }
        if(!(recover?SafeSD::recoverSource28(path,data,n):SafeSD::saveNewSource(path,data,n))) {
            notice(tr("SD : refus/echec; verifier fichier .MEX27-PENDING sur PC","SD: refused/failed; check .MEX27-PENDING on PC"));
            return false;
        }
        // Distinct scratch region in the 128 KiB text buffer; data may occupy its first 8193 bytes.
        if(localSave43){
            saveProgress43(80);
            draw();
        }
        char* check=textBuffer+16384;
        size_t got=0;
        if(!SafeSD::readText(path,check,SafeSource1322::MaxBytes+1,got) || got!=n || memcmp(data,check,n)) {
            notice(tr("SD : relecture ECHEC; fichier a verifier sur PC","SD: readback FAILED; check file on PC"));
            return false;
        }
        notice(path);
        return true;
    }
    bool copyFile1322(unsigned i,const char* name) {
        char path[FileBrowser7::PathSize], dest[80];
        size_t n=0;
        if(!sdGuard1322() || i>=entryCount || entries[i].directory || !filePath(i,path)) {
            notice(tr("SD : selection/STOP requis","SD: selection/STOP required"));
            return false;
        }
        const bool basic=FileBrowser7::kind(path)==FileBrowser7::Basic;
        if(!SafeSource1322::source(path,basic) || !SafeSource1322::destination(basic,name,dest,sizeof dest) ||
        !strcasecmp(path,dest) || !SafeSD::readText(path,textBuffer,SafeSource1322::MaxBytes+1,n)) {
            notice(tr("SD : copie ASM/BAS 8 Kio, nouveau nom requis","SD: ASM/BAS copy 8 KiB, new name required"));
            return false;
        }
        const bool ok=saveVerified1322(basic,name,textBuffer,n);
        // Refresh catalogue/revision even after a possible partial write, never retry automatically.
        listFiles();
        return ok;
    }
    // Web invokes these operations on the same listing used by TFT.
    // A successful rename/delete also updates the persistent shortcut catalogues.
    bool fileAction143(unsigned i, char operation, const char* name) {
        char path[FileBrowser7::PathSize], dest[FileBrowser7::PathSize];
        if (!sdGuard1322() || i >= entryCount || entries[i].directory || !filePath(i, path) ||
        !FileOps143::mutablePath(path) ||
        (operation == 'd' ? !FileOps143::confirmedName(path, name) :
        !FileOps143::destination(path, name, dest, sizeof dest))) {
            notice(tr("SD : chemin, nom ou STOP invalide", "SD: invalid path, name or STOP required"));
            return false;
        }
        const uint64_t bytes = entries[i].bytes;
        bool ok = false;
        if (operation == 'c') ok = SafeSD::copy143(path, name, bytes, reinterpret_cast<uint8_t*>(textBuffer));
        else if (operation == 'v') ok = SafeSD::recoverCopy28(path, name, bytes, reinterpret_cast<uint8_t*>(textBuffer));
        else if (operation == 'r') ok = SafeSD::rename143(path, name, bytes);
        else if (operation == 'd') ok = SafeSD::delete143(path, name, bytes);
        if (ok && (operation == 'r' || operation == 'd') && fileCatalogues1321) {
            for (unsigned group = 0; group < 3; ++group) {
                auto& list = fileCatalogues1321->lists[group];
                int old = list.find(path);
                if (old < 0) continue;
                if (operation == 'r') {
                    int duplicate = list.find(dest);
                    if (duplicate >= 0 && duplicate != old) {
                        list.remove(unsigned(duplicate));
                        old = list.find(path);
                    }
                    snprintf(list.items[old].path, sizeof list.items[old].path, "%s", dest);
                    list.items[old].bytes = bytes;
                }
                else list.remove(unsigned(old));
                if (group < 2) workspace141.mark(group, millis());
            }
        }
        notice(ok ? tr("SD : operation verifiee", "SD: operation verified") :
        (operation == 'c' || operation == 'v') ? tr("SD : verifier .MEX28-PENDING sur PC", "SD: check .MEX28-PENDING on PC") :
        tr("SD : refuse/echec; verifier sur PC, aucun ecrasement", "SD: refused/failed; check on PC, no overwrite"));
        // Invalidate all stale browser rows even on failure. Never retry a mutation automatically.
        if (fileMode1321 == 3) fileMode1321 = 0;
        listFiles();
        return ok;
    }
    uint32_t manageRevision26=0;
    // Bind TFT file mutations to the row actually presented when opening the dialog.
    static int mutationIndex58=-1;
    static uint64_t mutationSize58=0;
    static char mutationPath58[FileBrowser7::PathSize]{
    };
    static void captureMutation58(){
        manageRevision26=fileRevision;
        mutationIndex58=selected;
        mutationPath58[0]=0;
        mutationSize58=0;
        if(selected>=0&&unsigned(selected)<entryCount&&!entries[selected].directory&&filePath(unsigned(selected),mutationPath58))
        mutationSize58=entries[selected].bytes;
    }
    static bool mutationMatches58(){
        char path[FileBrowser7::PathSize];
        return view==FILES&&SafeSD::mounted&&manageRevision26==fileRevision&&selected==mutationIndex58&&selected>=0&&
        unsigned(selected)<entryCount&&!entries[selected].directory&&mutationPath58[0]&&
        entries[selected].bytes==mutationSize58&&filePath(unsigned(selected),path)&&!strcmp(path,mutationPath58);
    }
    static bool copyAvailable58(){
        char path[FileBrowser7::PathSize];
        return selected>=0&&unsigned(selected)<entryCount&&!entries[selected].directory&&filePath(unsigned(selected),path)&&FileOps143::mutablePath(path);
    }
    bool makeFolder26(const char* name,uint32_t revision) {
        char dest[FileBrowser7::PathSize];
        if(!sdGuard1322() || fileMode1321 || revision!=fileRevision ||
        !FileOps143::folderDestination(fileFolder,name,dest,sizeof dest)){
            notice(tr("SD : dossier, STOP ou reference invalide","SD: invalid folder, STOP or reference"));
            return false;
        }
        const bool ok=SafeSD::mkdir26(fileFolder,name);
        listFiles();
        notice(ok?tr("Dossier cree et verifie","Folder created and verified"):
        tr("Creation refusee/echec; verifier sur PC","Create refused/failed; check on PC"));
        return ok;
    }
    bool verified(const uint8_t*b,size_t n,const uint8_t*expected){
        uint8_t hash[32];
        return mbedtls_sha256(b,n,hash,0)==0&&!memcmp(hash,expected,32);
    }
    bool bootTutor(){
        static uint8_t* rom=nullptr;
        constexpr size_t romBytes=0x4000;
        if(!rom)rom=static_cast<uint8_t*>(heap_caps_malloc(romBytes,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
        if(!rom){
            notice(tr("Memoire ROM indisponible","ROM memory unavailable"));
            return false;
        }
        static constexpr uint8_t sha[]={
            0xf9,0xe6,0x4c,0x89,0x2e,0xe6,0xb7,0x04,0xd0,0x66,0x78,0xb9,0x6f,0x7a,0xf7,0xd6,0x85,0x61,0xd6,0xfb,0x09,0x79,0x05,0xaa,0x77,0x26,0xc8,0xf1,0x66,0xc9,0x3c,0x6b
        };
        bool got=SafeSD::readExact("/MEX68K/rom/tutor13.bin",rom,romBytes);
#if LOCAL_TUTOR
        if(!got&&sizeof localTutorRom==romBytes){
            memcpy(rom,localTutorRom,romBytes);
            got=true;
        }
#endif
        ready=false;
        forgetRam32();
        if(!got){
            notice("ROM absente / missing: /MEX68K/rom/tutor13.bin");
            return false;
        }
        if(!verified(rom,romBytes,sha)){
            notice(tr("Somme SHA-256 ROM TUTOR incorrecte","ROM TUTOR SHA-256 incorrect"));
            return false;
        }
        if(!mex_init(rom,romBytes,0)){
            notice(tr("Echec initialisation ROM / PSRAM","ROM / PSRAM initialization failed"));
            return false;
        }
        ready=true;
        entryKnown=false;
        entryAsmMap41=false;
        debugCompare=false;
        terminal.reset();
        termOffset=0;
        inputLen=0;
        input[0]=0;
        termUndo43.clear();
        strcpy(programName,"TUTOR 1.3");
        lastVerified43[0]=0;
        lastCPU=micros();
        cyclesAt=0;
        lastRate=millis();
        rate=0;
        notice("TUTOR 1.3 SHA-256 OK | SD SAFE");
        return true;
    }
    void cancelBasicOnReset();
    void resetTutor(bool discardBasic=false){
        if(!powerOn||!ready)return;
        if(!discardBasic&&protectBasic49())return;
        clearSerialBasic54();
        port2Close15();
        cancelBasicOnReset();
        mex_reset();
        forgetRam32();
        entryKnown=false;
        entryAsmMap41=false;
        debugCompare=false;
        terminal.reset();
        termOffset=0;
        inputLen=0;
        input[0]=0;
        termUndo43.clear();
        strcpy(programName,"TUTOR 1.3");
        lastVerified43[0]=0;
        notice("RESET TUTOR");
    }
    bool readBasicRom38(uint8_t (&bin)[2966]){
        static const uint8_t sha[]={
            0x22,0x79,0x3f,0x79,0x12,0xb7,0x90,0x36,0x28,0xfe,0xcf,0xba,0xfa,0x89,0x93,0xc1,0xb2,0x95,0x59,0xeb,0x9e,0x7f,0xee,0xd8,0xbb,0x4c,0xcb,0xb6,0xc8,0x81,0xd5,0x0f
        };
        bool got=SafeSD::readExact("/MEX68K/basic/tbi12.bin",bin,sizeof bin);
#if LOCAL_BASIC
        if(!got&&sizeof localBasicRom==sizeof bin){
            memcpy(bin,localBasicRom,sizeof bin);
            got=true;
        }
#endif
        if(!got){
            notice(tr("Fichier Tiny BASIC absent","Tiny BASIC file missing"));
            return false;
        }
        if(!verified(bin,sizeof bin,sha)){
            notice(tr("Tiny BASIC : fichier non valide","Tiny BASIC: invalid file"));
            return false;
        }
        return true;
    }
    void startBasic(){
        if(protectBasic49())return;
        if(!ready||!powerOn||entryKnown||strcmp(programName,"TUTOR 1.3")||mex_is_stopped()||!strstr(terminal.line(terminal.last()),"TUTOR  1.3 >")){
            notice(tr("Attendre invite TUTOR (CPU RUN)","Wait for TUTOR prompt (CPU RUN)"));
            return;
        }
        static uint8_t bin[2966];
        if(!readBasicRom38(bin))return;
        port2Close15();
        if(!mex_load(0x900,bin,sizeof bin,0x900)){
            notice(tr("Chargement BASIC echoue","BASIC load failed"));
            return;
        }
        forgetRam32();
        entryPC=0x900;
        entryKnown=true;
        entryAsmMap41=false;
        debugCompare=false;
        strcpy(programName,"Tiny BASIC 1.2");
        mex_resume();
        setView(TERM);
        notice("Tiny BASIC 1.2 | SHA-256 OK");
    }
    extern bool basicSending;
    extern bool basicWaitTutor38;
    bool sendText(const char*s){
        if(basicWaitTutor38){
            notice(tr("Demarrage BASIC en cours","BASIC startup in progress"));
            return false;
        }
        if(!ready||!powerOn){
            notice(tr("Allumer la carte ; ROM requise","Power on; ROM required"));
            return false;
        }
        if(mex_is_stopped()){
            notice(tr("CPU arrete : lancer RUN","CPU stopped: RUN required"));
            return false;
        }
        if(mex_pending_input()+strlen(s)>4096){
            notice(tr("File reception pleine","Receive queue full"));
            return false;
        }
        if(!basicSending&&*s){
            forgetRam32();
            mex_note_program_change52();
        }
        while(*s){
            if(!mex_send(uint8_t(*s++))){
                notice(tr("File reception pleine","Receive queue full"));
                return false;
            }
        }
        dirty=true;
        return true;
    }

    void append(char c){
        if(c==8){
            if(inputLen)input[--inputLen]=0;
        }
        else if(inputLen+1<sizeof input){
            input[inputLen++]=c;
            input[inputLen]=0;
        }
        dirty=true;
    }
    bool importBasic8(const char* source);
    void basicOpened32(const char* name,const char* path);
    void tapeSelect9(const char* path);
    enum class Transition50 {
        Tutor, PowerOff, Restart, AsmLoad, AsmDebug, AsmRun,
        BasicLoad, BasicRun, Workshop, S19Load, BasicNew, Replay, Checkpoint };
    static Transition50 transition50=Transition50::Tutor;
    static uint32_t transitionRevision50=0;
    static bool transitionPending50=false;
    static bool transitionMachine52=false, machineSaving52=false, machineWasRunning52=false;
    static uint32_t machineTransitionGeneration52=0;
    static bool protectedObject52(){
        return powerOn&&ready&&!basicActive()&&entryKnown&&objectKnown52()&&entryPC==objectEntry52&&
        entryPC>=MEX_ASM_BASE&&objectContains52(entryPC-MEX_ASM_BASE)&&
        objectContains52(entryPC-MEX_ASM_BASE+1);
    }
    static bool transitionContext52(){
        return transitionMachine52?protectedObject52()&&machineTransitionGeneration52==mex_image_generation52():basicActive();
    }
    static uint32_t transitionToken51=0;
    static bool transitionOutcome51=false;
    static unsigned transitionWorkKind51=0, transitionWorkIndex51=0;
    static char* transitionS1951=nullptr;
    static char transitionS19Name51[80]{
    };
    static bool transitionS19Debug51=true, transitionS19Tutor53=false;
    static void releaseS1951(){
        if(transitionS1951)heap_caps_free(transitionS1951);
        transitionS1951=nullptr;
        transitionS19Tutor53=false;
    }
    static void requestTransition50(Transition50 target);
    static bool stageS1951(const char* source,const char* name,bool debug);
    static bool loadS1951(const char* source,const char* name,bool debug);
    static bool basicAction51(Transition50 target,bool resetAllowed);
    static bool isNewCommand51(const char* line);
    static bool workPrepare47(bool confirmed,bool discardBasic=false);
    static bool workRequest51();
    static void resumeWorkshop51();
    static bool checkpointRequest51();
    static bool tape46Busy();
    static unsigned binBase52=0;
    static uint32_t binFileRevision52=0;
    static int binFileIndex57=-1;
    static char binFilePath57[FileBrowser7::PathSize]{
    };
    static uint64_t binFileSize57=0;
    static bool binSelection57(){
        char path[FileBrowser7::PathSize];
        return view==FILES&&SafeSD::mounted&&fileRevision==binFileRevision52&&
        selected>=0&&selected==binFileIndex57&&unsigned(selected)<entryCount&&
        !entries[selected].directory&&entries[selected].bytes==binFileSize57&&
        selectedKind()==FileBrowser7::Bin&&filePath(unsigned(selected),path)&&
        !strcmp(path,binFilePath57);
    }
    static constexpr size_t BinLimit52=10240;
    static bool binRange52(size_t count,unsigned base,unsigned entry){
        return count>=2&&count<=BinLimit52&&base>=MEX_ASM_BASE&&base<0x8000u&&
        count<=0x8000u-base&&entry>=base&&entry-base<count-1&&!(entry&1u);
    }
    static bool loadBinTft52(unsigned base,unsigned entry){
        if(view!=FILES||selected<0||unsigned(selected)>=entryCount||selectedKind()!=FileBrowser7::Bin||
        !ready||!powerOn||!SafeSD::mounted||basicSending||basicWaitTutor38||tape46Busy()||transitionPending50)return false;
        if(!binSelection57()||entries[selected].bytes>BinLimit52)return false;
        const size_t count=static_cast<size_t>(entries[selected].bytes);
        if(!binRange52(count,base,entry))return false;
        char path[FileBrowser7::PathSize];
        if(!filePath(unsigned(selected),path)||!textBuffer)return false;
        auto* bytes=static_cast<uint8_t*>(heap_caps_malloc(count,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
        if(!bytes)return false;
        bool ok=SafeSD::readExact(path,bytes,count);
        size_t pos=0;
        if(ok){
            for(size_t i=0;i<count&&ok;i+=32){
                const unsigned chunk=unsigned(std::min<size_t>(32,count-i));
                ok=Cassette46::srec(textBuffer,24577,pos,'1',uint16_t(base+i),bytes+i,chunk);
            }
            if(ok)ok=Cassette46::srec(textBuffer,24577,pos,'9',uint16_t(entry),nullptr,0);
        }
        heap_caps_free(bytes);
        if(!ok)return false;
        const char* name=entries[selected].name;
        if(basicActive()||protectedObject52()){
            if(!stageS1951(textBuffer,name,true))return false;
            requestTransition50(Transition50::S19Load);
            if(!transitionPending50){
                releaseS1951();
                return false;
            }
            return true;
        }
        return loadS1951(textBuffer,name,true);
    }
    bool checkpointRestore17(bool confirmed,bool discardBasic=false);
    bool openSelected(bool replace=false) {
        if(selected<0||unsigned(selected)>=entryCount)return false;
        if(entries[selected].directory)return fileEnter(selected);
        const char* name=entries[selected].name;
        const auto kind=selectedKind();
        if(kind==FileBrowser7::Wav){
            char path[FileBrowser7::PathSize];
            if(!filePath(selected,path))return false;
            fileRecent1321(path,entries[selected].bytes);
            tapeSelect9(path);
            return true;
        }
        if(kind!=FileBrowser7::Asm&&kind!=FileBrowser7::S19&&kind!=FileBrowser7::Basic){
            notice(tr("Catalogue : apercu texte sur Web","Catalogue: text preview on Web"));
            return false;
        }
        if(!replace){
            notice(tr("Confirmation requise","Confirmation required"));
            return false;
        }
        char path[FileBrowser7::PathSize];
        size_t count=0;
        if(!filePath(selected,path)||!textBuffer||!SafeSD::readText(path,textBuffer,24577,count)||!FileBrowser7::printable(textBuffer,count)){
            notice(tr("Lecture impossible : ASCII, 24 Kio max.","File read failed / ASCII / 24 KiB maximum"));
            return false;
        }
        if(kind==FileBrowser7::Basic && !strncmp(path,"/MEX68K/tapes/basic/",sizeof("/MEX68K/tapes/basic/")-1)){
            fileRecent1321(path,entries[selected].bytes);
            tapeSelect9(path);
            return true;
        }
        if(kind==FileBrowser7::Basic){
            const uint64_t bytes=entries[selected].bytes;
            if(!importBasic8(textBuffer))return false;
            basicOpened32(name,path);
            fileRecent1321(path,bytes);
            return true;
        }
        if(kind==FileBrowser7::Asm){
            if(!StudioDraft42::nameValid(name)||!importFree(textBuffer,name)){
                notice(tr("Source refusee : ASCII / nom / 8192 octets","Source rejected: ASCII / name / 8192 bytes"));
                return false;
            }
            snprintf(sourceSDPath,sizeof sourceSDPath,"%s",path);
            selectAsmProfile42(profileForPath42(path));
            asm32.stored();
            // Opening the exact saved source again does not create fictitious stale RAM.
            if(ready&&mex_is_stopped()&&asm32.known&&loadedMapValid&&loadedSource33&&!ramUncertain32&&
            !strcmp(programName,name)&&!strcmp(loadedSource33->text,freeEditor->draft.text)&&
            loadedSource33->intact([](unsigned a){return mex_peek(a);}))asm32.installed();
            fileRecent1321(path,entries[selected].bytes);
            setView(ASM);
            notice(tr("Programme ouvert - pret a verifier","Program opened - ready to check"));
            return true;
        }
        if(basicActive()||protectedObject52()){
            if(!stageS1951(textBuffer,name,true))return false;
            requestTransition50(Transition50::S19Load);
            if(!transitionPending50){
                releaseS1951();
                return false;
            }
            return true;
        }
        if(!ready||!srecData||!seen){
            notice(tr("ROM et PSRAM requises","ROM / PSRAM required"));
            return false;
        }
        SRecordImage image{
        };
        const char* err=nullptr;
        asm32.assembled(false);
        if(!parseSRecord(textBuffer,srecData,seen,0x8000-0x900,image,err)){
            notice(err?err:tr("S19 invalide","S19 invalid"));
            return false;
        }
        mex_pause();
        if(!loadObject52(srecData,seen,image.start-0x900u+image.size,image.entry)){
            notice(tr("Chargement S19 echoue","S19 load failed"));
            return false;
        }
        forgetRam32();
        ramUncertain32=false;
        entryKnown=true;
        entryAsmMap41=false;
        entryPC=image.entry;
        mem=entryPC&0xfffff0u;
        debugCompare=false;
        fileRecent1321(path,entries[selected].bytes);
        snprintf(programName,sizeof programName,"%.75s",name);
        setView(DEBUG);
        notice(tr("S19 charge ; CPU arrete","S19 OK | CPU STOP"));
        return true;
    }
    unsigned termScrollMax18();
    void termScroll18(int delta) {
        termOffset=max(0,min(int(termScrollMax18()),termOffset+delta));
        dirty=true;
    }
    // HOME uses the same retained ACIA1 output as the full terminal. The photo
    // contains no preprinted terminal output, and this preview never consumes bytes.
    void drawHomeCrt21(){
        using namespace HomeCrt21;
        for(int y=0;y<HomeCrt21::H;++y)
        memcpy(gfx::fb+(Y+y)*800+X,Photo+y*W,W*sizeof(uint16_t));
        if(!ready)return;
        Visible<Columns,Rows> visible;
        visible.capture(terminal);
        const uint16_t phosphor=rgb(255,215,132);
        for(unsigned row=0;row<visible.size();++row){
            const char* text=visible.line(row);
            for(unsigned col=0;text[col];++col){
                const unsigned c=static_cast<unsigned char>(text[col]);
                if(c<32||c>126)continue;
                const auto& glyph=Glyphs[c-32];
                for(int gy=0;gy<13;++gy)
                for(int gx=0;gx<CellW;++gx)
                if(glyph[gy]&(1u<<gx))
                gfx::fb[(Y+TextY+int(row)*CellH+gy)*800+X+TextX+int(col)*CellW+gx]=phosphor;
            }
        }
    }
    void drawTerminal(int x,int y,int w,int h){
        rect(x,y,w,h,black);
        unsigned rows=(h-14)/19;
        uint32_t bottom=terminal.top(rows,terminal.last());
        uint32_t top=terminal.top(rows,bottom>=unsigned(termOffset)?bottom-termOffset:0);
        for(unsigned i=0;i<rows&&top+i<=terminal.last();++i){
            decoupe(x+5,y+5,x+w-5,y+h-5);
            texte(x+8,y+7+i*19,terminal.line(top+i),POLICE_16,mint);
            sans_decoupe();
        }
    }
    const char* keys="1234567890QWERTYUIOPASDFGHJKL:ZXCVBNM.,-";
    const char* symbolKeys="1234567890!@#$%^&*()[]{}<>/=?+\\|;:\"'.,_-`~";
    static_assert(sizeof("1234567890QWERTYUIOPASDFGHJKL:ZXCVBNM.,-")==41,"keyboard layout");
    char keyAt(int i){
        return symbols?(i<int(strlen(symbolKeys))?symbolKeys[i]:' '):keys[i];
    }
    void drawPower(){
        // Keep the vintage marquee, but lower its idle redraw rate.
        PowerMotorola::draw(!en,millis(),SafeSD::mounted,radio,seq.pending);
        if(studioObserved!=studioSaved) TypeUI::bounded(45,253,710,
        tr("Brouillon en RAM : rallumer puis sauver avant debrancher", "Draft in RAM: power on and save before unplugging"),amber,POLICE_16);
        if(workspace141.mask) TypeUI::bounded(45,273,710,
        tr("Favoris / Academy : session RAM non sauvegardee", "Favorites / Academy: unsaved RAM session"),amber,POLICE_16);
        if(offAt){
            uint32_t t=millis()-offAt;
            if(t<420)PowerMotorola::closeMask(t);
            else {
                offAt=0;
                powerTrace("OFF_STABLE");
            }
        }
    }

    static void completeTransition50();
    static void cancelTransition50();
    static void off(bool discardBasic=false);
    static void restart50(bool discardBasic=false);
    static void requestTutor47();
    static void requestReset49();
    static void drawTutorTransition47();
    static void tapTutorTransition47(int x,int y);
    static void requestBasicSave47();
#include "StudioRC3UI_impl.h"
    bool saveDraft1322(bool basic,const char* name,const char* folder=nullptr,bool recover=false);
#include "AcademyChecks136.h"
    char saveFolder32[FileBrowser7::PathSize]{
    };
    void saveDialog1322(bool basic);
    bool openTutorAsm42();
#include "FreeTextUI_impl.h"
#include "Workspace141_impl.h"
    void cpuToggle();
    bool abortBoard43();
    const char* loadedIdentity43();
#include "TutorBasic8_impl.h"
    static unsigned basicRevision56(){
        return basicDraft.revision;
    }
    // S1 is an autovectored IRQ7, not a byte sent to the serial terminal.
    bool abortBoard43(){
        if(!powerOn||!ready||!mex_irq(7,0)){
            notice(tr("ABORT refuse","ABORT refused"));
            return false;
        }
        basicCancel("ABORT S1");
        forgetRam32();
        entryKnown=false;
        debugCompare=false;
        notice("ABORT S1 / IRQ7");
        return true;
    }
#include "DebugLayout9_impl.h"
#include "TapeStudio9_impl.h"
#include "VintageTape46_impl.h"
    static View tutorOrigin47=TERM;
    static void captureFinished47(){
        if(!captureBytes47){
            cancelTransition50();
            notice(tr("Aucun programme BASIC en RAM : confirmer le retour","No BASIC program in RAM: confirm return"));
            return;
        }
        if(!SafeSD::mounted||!tape46Ensure()){
            cancelTransition50();
            notice(tr("SD indisponible : programme conserve","SD unavailable: program retained"));
            return;
        }
        strcpy(basicWire,basicNormalized34);
        mex_pause();
        captureReady47=true;
        snprintf(captureName47,sizeof captureName47,"%.75s",basicLoadedKnown32?basicLoadedName32:"RAM_BASIC.BAS");
        openTape46(true,true);
        k46->capturedBasic47=true;
        k46->returnAfter=false;
        k46->recType=0;
        notice(tr("Choisir la cassette puis REC","Choose tape then REC"));
    }
    static void requestBasicSave47(){
        const bool pendingNew=transitionPending50&&transition50==Transition50::BasicNew&&isNewCommand51(input);
        if(!basicActive()||basicSending||basicWaitTutor38||mex_pending_input()||(inputLen&&!pendingNew)||!BasicList32::prompt(terminal.line(terminal.last()))||!SafeSD::mounted||*mex_fault()){
            cancelTransition50();
            notice(tr("Attendre l'invite BASIC > et inserer la SD","Wait for BASIC > prompt and insert SD"));
            return;
        }
        // A paused interpreter at a verified prompt can resume for LIST. No NEW is sent here.
        if(mex_is_stopped()&&!mex_resume()){
            cancelTransition50();
            notice(tr("Reprise BASIC refusee","BASIC resume refused"));
            return;
        }
        setView(TERM);
        captureBytes47=captureLast47=0;
        basicWire[0]=0;
        captureReady47=false;
        basicSending=true;
        if(!basicSendPhase32(BasicPhase32::Capture47,"LIST\r",millis()))basicCancel(tr("LIST refuse","LIST refused"));
        else notice(tr("Lecture du programme BASIC en RAM...","Reading BASIC program in RAM..."));
    }
    static bool stageS1951(const char* source,const char* name,bool debug){
        if(transitionPending50||basicSending||basicWaitTutor38||tape46Busy()||captureReady47||
        !ready||!srecData||!seen||!source||strlen(source)>K46::MaxPayload||*mex_fault()){
            notice(tr("Chargement indisponible","Load unavailable"));
            return false;
        }
        SRecordImage image{
        };
        const char* error=nullptr;
        asm32.assembled(false);
        if(!parseSRecord(source,srecData,seen,MEX_ASM_RAM,image,error)){
            notice(error?error:tr("S19 invalide","Invalid S19"));
            return false;
        }
        releaseS1951();
        const size_t size=strlen(source)+1;
        transitionS1951=static_cast<char*>(heap_caps_malloc(size,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
        if(!transitionS1951){
            notice(tr("PSRAM insuffisante","Insufficient PSRAM"));
            return false;
        }
        memcpy(transitionS1951,source,size);
        snprintf(transitionS19Name51,sizeof transitionS19Name51,"%.75s",name);
        transitionS19Debug51=debug;
        transitionS19Tutor53=false;
        return true;
    }
    static bool loadS1951(const char* source,const char* name,bool debug){
        if(!ready||!srecData||!seen||!source||*mex_fault())return false;
        SRecordImage image{
        };
        const char* error=nullptr;
        asm32.assembled(false);
        if(!parseSRecord(source,srecData,seen,MEX_ASM_RAM,image,error)){
            notice(error?error:tr("S19 invalide","Invalid S19"));
            return false;
        }
        const bool running=!mex_is_stopped();
        mex_pause();
        if(!loadObject52(srecData,seen,image.start-MEX_ASM_BASE+image.size,image.entry)){
            if(running)mex_resume();
            notice(tr("Chargement refuse","Load refused"));
            return false;
        }
        forgetRam32();
        ramUncertain32=false;
        entryKnown=true;
        entryAsmMap41=false;
        entryPC=image.entry;
        mem=entryPC&0xfffff0u;
        debugCompare=false;
        disFollow=true;
        doubleRow=-1;
        snprintf(programName,sizeof programName,"%.75s",name);
        setView(debug?DEBUG:ASM);
        notice(tr("S19 charge ; CPU arrete","S19 OK | CPU STOP"));
        return true;
    }
    static bool basicAction51(Transition50 target,bool resetAllowed){
        if(basicActive()||protectedObject52()){
            if(transitionPending50||basicSending||basicWaitTutor38||tape46Busy()||captureReady47)return false;
            if(basicActive()&&target==Transition50::BasicRun&&basicLoadedKnown32&&basicLoadedRevision32==basicDraft.revision)
            return basicRun32();
            const char* canonical=basicCanonical34(true);
            if(!canonical||!*canonical)return false;
            requestTransition50(target);
            return transitionPending50;
        }
        return target==Transition50::BasicRun?basicExecute38(resetAllowed):basicLoad32();
    }
    static const char* transitionLabel50(Transition50 target){
        switch(target){
            case Transition50::PowerOff:return "POWER OFF";
            case Transition50::Restart:return tr("Relancer ESP32","Restart ESP32");
            case Transition50::AsmLoad:return tr("Charger ASM","Load ASM");
            case Transition50::AsmDebug:return tr("Deboguer ASM","Debug ASM");
            case Transition50::AsmRun:return tr("Executer ASM","Run ASM");
            case Transition50::BasicLoad:return tr("Remplacer le BASIC en RAM","Replace BASIC in RAM");
            case Transition50::BasicRun:return tr("Executer un autre BASIC","Run another BASIC program");
            case Transition50::Workshop:return tr("Preparer l'exercice","Prepare lesson");
            case Transition50::S19Load:return tr("Charger le code machine S19","Load S19 machine code");
            case Transition50::BasicNew:return tr("Effacer le BASIC en RAM (NEW)","Clear BASIC in RAM (NEW)");
            case Transition50::Replay:return tr("Rejouer depuis le debut","Replay from entry");
            case Transition50::Checkpoint:return tr("Restaurer la capture CPU/RAM","Restore CPU/RAM checkpoint");
            default:return tr("Passer a TUTOR","Switch to TUTOR");
        }
    }
    static void requestTransition50(Transition50 target){
        // a navigation may close the dialog without clearing its old token.
        // Reclaim only a dormant orphan, never an active save/transfer, and never
        // execute the abandoned action or return to its obsolete origin view.
        if(transitionPending50&&editKind!=EDIT_RETURN_TUTOR40&&!machineSaving52&&
        !captureTransition47&&!basicSending&&!basicWaitTutor38&&!tape46Busy()&&!captureReady47){
            transitionPending50=false;
            transitionMachine52=machineWasRunning52=false;
            transitionOutcome51=false;
            releaseS1951();
            ++transitionToken51;
        }
        if(transitionPending50||basicSending||basicWaitTutor38||tape46Busy()||captureReady47){
            notice(tr("Terminer le transfert avant de changer","Finish transfer before switching"));
            return;
        }
        clearSerialBasic54();
        tutorOrigin47=view;
        transition50=target;
        transitionPending50=true;
        ++transitionToken51;
        transitionMachine52=protectedObject52();
        machineSaving52=machineWasRunning52=false;
        machineTransitionGeneration52=mex_image_generation52();
        transitionRevision50=(target==Transition50::BasicLoad||target==Transition50::BasicRun)?basicDraft.revision:asm32.revision;
        openEdit(EDIT_RETURN_TUTOR40);
    }
    static void cancelTransition50(){
        const bool pending=transitionPending50;
        const bool resumeMachine=machineSaving52&&machineWasRunning52&&transitionContext52();
        transitionPending50=false;
        captureTransition47=false;
        releaseS1951();
        transitionMachine52=machineSaving52=machineWasRunning52=false;
        if(pending){
            editKind=-1;
            if(view==TAPE&&tutorOrigin47==TAPE){
                tape46Leave();
                tape46Enter();
            }
            else if(view!=tutorOrigin47)setView(tutorOrigin47);
        }
        if(resumeMachine&&ready&&mex_is_stopped())mex_resume();
        dirty=true;
    }
    static void completeTransition50(){
        transitionOutcome51=false;
        const auto target=transitionPending50?transition50:Transition50::Tutor;
        const auto revision=transitionRevision50;
        const bool machine=transitionMachine52, valid=transitionContext52();
        const bool resumeMachine=machineSaving52&&machineWasRunning52;
        transitionPending50=false;
        captureTransition47=false;
        transitionMachine52=machineSaving52=machineWasRunning52=false;
        if(k46&&view==TAPE){
            k46->capturedBasic47=false;
            captureReady47=false;
        }
        editKind=-1;
        if(!valid){
            releaseS1951();
            notice(tr("Programme actif modifie : action annulee","Active program changed: action cancelled"));
            return;
        }
        if(target==Transition50::Replay||target==Transition50::Checkpoint){
            setView(DEBUG);
            const bool running=!mex_is_stopped();
            mex_pause();
            transitionOutcome51=target==Transition50::Replay?replayEntry15(true):checkpointRestore17(true,true);
            if(!transitionOutcome51){
                if(running)mex_resume();
                notice(tr("Restauration refusee : programme conserve","Restore refused: program retained"));
            }
            else notice(tr("Etat restaure - CPU arrete","State restored - CPU stopped"));
            return;
        }
        if(target==Transition50::BasicNew){
            setView(TERM);
            if(!BasicList32::prompt(terminal.line(terminal.last()))||mex_pending_input()||*mex_fault()){
                notice(tr("Attendre l'invite BASIC > : NEW non transmis","Wait for BASIC > prompt: NEW not sent"));
                return;
            }
            if(mex_is_stopped()&&!mex_resume())return;
            transitionOutcome51=sendText("NEW\r");
            if(transitionOutcome51){
                history8("NEW");
                resetHistoryNav133();
                inputLen=0;
                input[0]=0;
                termUndo43.clear();
                notice(tr("NEW transmis - attendre l'invite BASIC","NEW sent - wait for BASIC prompt"));
            }
            return;
        }
        if(target==Transition50::BasicLoad||target==Transition50::BasicRun){
            setView(BASIC);
            if(revision!=basicDraft.revision||!basicCanonical34(true)){
                if((!machine||resumeMachine)&&mex_is_stopped())mex_resume();
                notice(tr("Source BASIC modifiee : programme conserve","BASIC draft changed: program retained"));
                return;
            }
            if(!machine&&mex_is_stopped())mex_resume();
            transitionOutcome51=target==Transition50::BasicRun?basicExecute38(true):machine?basicExecute38(true,false):basicLoad32();
            if(!transitionOutcome51&&resumeMachine&&mex_is_stopped())mex_resume();
            return;
        }
        if(target==Transition50::Workshop){
            resumeWorkshop51();
            if(!transitionOutcome51&&resumeMachine&&mex_is_stopped())mex_resume();
            return;
        }
        if(target==Transition50::S19Load){
            char* source=transitionS1951;
            transitionS1951=nullptr;
            const bool ok=loadS1951(source,transitionS19Name51,transitionS19Debug51);
            transitionOutcome51=ok;
            if(ok&&tutorOrigin47==TAPE&&k46)++k46->playSerial;
            if(ok&&transitionS19Tutor53)setView(TERM);
            transitionS19Tutor53=false;
            if(source)heap_caps_free(source);
            if(!ok){
                setView(tutorOrigin47);
                if((!machine||resumeMachine)&&mex_is_stopped())mex_resume();
                notice(tr("S19 refuse : programme conserve","S19 refused: program retained"));
            }
            return;
        }
        switch(target){
            case Transition50::PowerOff:off(true);
            return;
            case Transition50::Restart:restart50(true);
            return;
            case Transition50::AsmLoad:case Transition50::AsmDebug:case Transition50::AsmRun:
            if(asm32.revision!=revision||!freeBuild(false,false)){
                setView(tutorOrigin47);
                if((!machine||resumeMachine)&&mex_is_stopped())mex_resume();
                notice(tr("Source ASM modifiee ou invalide : programme conserve","ASM source changed or invalid: program retained"));
                return;
            }
            setView(ASM);
            if(!machine)resetTutor(true);
            transitionOutcome51=prepareAsm38(target==Transition50::AsmRun,target==Transition50::AsmLoad);
            if(!transitionOutcome51&&resumeMachine&&mex_is_stopped())mex_resume();
            return;
            default:setView(TERM);
            resetTutor(true);
            transitionOutcome51=true;
            return;
        }
    }
    static void requestTutor47(){
        if(basicSending||basicWaitTutor38||tape46Busy()){
            notice(tr("Terminer le transfert avant de changer","Finish transfer before switching"));
            return;
        }
        if(!basicActive()){
            setView(TERM);
            return;
        }
        requestTransition50(Transition50::Tutor);
    }
    static void requestReset49(){
        if(basicActive()||protectedObject52()){
            requestTransition50(Transition50::Tutor);
            return;
        }
        resetTutor();
    }
    static void drawTutorTransition47(){
        title(28,92,transitionLabel50(transition50));
        TypeUI::bounded(28,145,744,transitionMachine52?
        tr("Le code machine en RAM risque d'etre perdu.","The machine code in RAM may be lost."):
        tr("Le programme BASIC en RAM risque d'etre perdu.","The BASIC program in RAM may be lost."),amber,POLICE_22);
        button(28,200,744,54,tr("Sauvegarder sur K7 et continuer","Save to tape and continue"),green);
        button(28,265,744,54,tr("Continuer sans sauvegarder","Continue without saving"),red);
        button(28,330,744,54,tr("Rester dans le Studio actuel","Stay in current Studio"));
    }
    static void tapTutorTransition47(int x,int y){
        if((x>=669&&y>=80&&y<118)||(y>=330&&y<384)){
            cancelTransition50();
            return;
        }
        if(x<28||x>=772)return;
        if(y>=200&&y<254){
            editKind=-1;
            if(transitionMachine52){
                if(!transitionContext52()||!SafeSD::mounted){
                    cancelTransition50();
                    notice(tr("SD ou programme indisponible : action annulee","SD or program unavailable: action cancelled"));
                    return;
                }
                machineWasRunning52=!mex_is_stopped();
                machineSaving52=true;
                openTutorTape461(true);
                if(view!=TAPE){
                    cancelTransition50();
                    return;
                }
                k46->manualRange=false;
                k46->dialog=0;
                k46->recType=2;
                notice(tr("Choisir K7 puis REC deux fois","Choose tape then tap REC twice"));
            }
            else{
                captureTransition47=true;
                requestBasicSave47();
            }
        }
        else if(y>=265&&y<319){
            completeTransition50();
        }
    }

#include "SdExport91_impl.h"
    bool saveDraft1322(bool basic,const char* name,const char* folder,bool recover) {
        const char* data=basic?basicCanonical34():(freeEditor?freeEditor->draft.text:nullptr);
        if(!data)return false;
        if (!saveVerified1322(basic,name,data,data?strlen(data):0,folder,recover)) return false;
        char path[FileBrowser7::PathSize];
        if (!(folder ? FileOps143::sourceDestination(basic,folder,name,path,sizeof path) :
        SafeSource1322::destination(basic,name,path,sizeof path))) return false;
        if (basic) {
            basicOpened32(name,path);
        }
        else {
            snprintf(sourceSDPath,sizeof sourceSDPath,"%s",path);
            if (strcmp(freeEditor->draft.name,name)) {
                snprintf(freeEditor->draft.name,sizeof freeEditor->draft.name,"%s",name);
                // New file identity: keep RAM provenance but do not imply source correspondence.
                asm32.edited();
                freeResult={
                };
            }
            asm32.stored();
        }
        notice(tr("Programme enregistre", "Program saved"));
        return true;
    }
    void saveDialog1322(bool basic) {
        const char* path=basic?basicPath32:sourceSDPath;
        const char* name=basic?basicName32:(freeEditor?freeEditor->draft.name:"PROGRAM.ASM");
        studioDialog(18);
        snprintf(saveFolder32,sizeof saveFolder32,"%s",basic?"/MEX68K/basic":"/MEX68K/asm");
        if (*path && !strncmp(path,basic?"/MEX68K/basic/":"/MEX68K/asm/",basic?14:12)) {
            const char* slash=strrchr(path,'/');
            if (slash && size_t(slash-path)<sizeof saveFolder32) {
                memcpy(saveFolder32,path,size_t(slash-path));
                saveFolder32[slash-path]=0;
            }
            Workflow32::copyName(studioInput,sizeof studioInput,basic,millis());
            notice(tr("Enregistrer une copie", "Save a copy"));
        }
        else {
            char dest[FileBrowser7::PathSize];
            if (SafeSource1322::destination(basic,name,dest,sizeof dest))
            snprintf(studioInput,sizeof studioInput,"%s",name);
            else snprintf(studioInput,sizeof studioInput,"PROGRAM.%s",basic?"BAS":"ASM");
            notice(tr("Enregistrer le programme", "Save program"));
        }
    }
    void saveBeforeOpen38(){
        const auto kind=selectedKind();
        if(kind!=FileBrowser7::Asm&&kind!=FileBrowser7::Basic)return;
        if(!SafeSD::mounted){
            notice(tr("Inserez la carte SD","Insert SD card"));
            return;
        }
        if(!filePath(unsigned(selected),pendingOpenPath38))return;
        pendingFileRev38=fileRevision;
        setView(kind==FileBrowser7::Basic?BASIC:ASM);
        pendingOpen38=true;
        saveDialog1322(kind==FileBrowser7::Basic);
    }
    void finishDraft55(){
        const auto action=draftAction55;
        char name[80];
        snprintf(name,sizeof name,"%s",draftNewName55);
        const auto example=draftExample55;
        cancelDraft55();
        if(action==DraftAction55::NewAsm&&view==ASM){
            if(importFree("    ORG $1400\n",name)){
                freeEditor->keyboard=true;
                notice(tr("Nouvelle source ; RAM inchangee","New source | RAM unchanged"));
            }
        }
        else if(view==BASIC){
            if(action==DraftAction55::NewBasic){
                basicNew();
                if(auto* e=syncBasicEditor34())e->keyboard=true;
            }
            else if(action==DraftAction55::ExampleBasic){
                example8=example;
                basicExample();
            }
            else if(action==DraftAction55::OpenBasic)basicLoad();
            else if(action==DraftAction55::LegacyBasic)basicLoadLegacy30();
        }
    }
    void finishOpen38(){
        if(draftAction55!=DraftAction55::None){
            finishDraft55();
            return;
        }
        if(!pendingOpen38)return;
        pendingOpen38=false;
        char path[FileBrowser7::PathSize]{
        };
        if(pendingFileRev38!=fileRevision||selected<0||!filePath(unsigned(selected),path)||strcmp(path,pendingOpenPath38)){
            notice(tr("Enregistre; ouvrir de nouveau le fichier","Saved; open the file again"));
            return;
        }
        openSelected(true);
    }
    void menuActionRC45(NavRC45::Action action);
    bool fileInfo24();
#include "CaptureUI59_impl.h"
#include "SettingsRC18_impl.h"
#include "LearningRC17_impl.h"
    // drawer style: common render/hit geometry and variable action counts.
    static NavRC45::List currentMenu39(bool general) {
        if(!general&&view==TERM&&basicActive())return NavRC45::list(NavRC45::terminalBasic39);
        return NavRC45::menu(unsigned(view),general);
    }
    void drawerRC45(int side, int offset) {
        const int x=side==1?offset-320:800-offset;
        const auto dark=rgb(15,31,45), fill=rgb(32,59,76), highlight=rgb(40,105,117);
        rect(x,0,320,480,dark);
        rect(side==1?x+318:x,0,2,480,rgb(68,173,205));
        auto key=[&](int bx,int by,int w,int h,const char* text,uint16_t color) {
            rect_arrondi(bx,by,w,h,10,ActionColors::color(text,color));
            TypeUI::label(bx,by,w,h,text,white);
        };
        TypeUI::label(x+12,8,146,55,side==1?tr("Actions","Actions"):"Navigation",white,POLICE_22);
        if(side==1)key(x+166,10,80,50,tr("Aide","Help"),rgb(155,102,18));
        key(x+252,10,58,50,"X",fill);
        const auto items=currentMenu39(side==2);
        for(unsigned i=0;i<items.count;++i) {
            const auto& item=items.items[i];
            const bool active=side==2&&NavRC45::destination(item.action)==int(view==TERM&&basicActive()?BASIC:view);
            iconButton40(x+12,NavRC45::rowY(items,i),296,NavRC45::height(items),(en?item.en:item.fr),NavRC45::icon40(item.action),item.action==NavRC45::A::Home?green:(active?highlight:fill),true);
        }
    }
    // Keep draft and loaded image separate. A terminal command can invalidate
    // provenance; the previous filename remains explicitly historical, never confirmed.
    const char* loadedIdentity43(){
        if(!ready||!powerOn)return tr("Carte inactive","Board inactive");
        if(!ramUncertain32)return basicLoadedKnown32?basicLoadedName32:programName;
        const unsigned pc=mex_reg(MEX_PC)&0xffffffu;
        if(pc>=0x8000u&&pc<0xc000u)return "TUTOR 1.3 (ROM)";
        if(basicActive())return "Tiny BASIC 1.2";
        return tr("Origine non verifiee","Origin unverified");
    }
    static bool draftBasic43(){
        return view==BASIC||(view!=ASM&&lastBasicEditor43);
    }
    static void editorLabel43(char* out,size_t cap){
        const bool basic=draftBasic43();
        const char* name=basic?basicName32:(freeEditor?freeEditor->draft.name:"PROGRAM.ASM");
        const bool changed=basic?(!basicSavedKnown30||basicSavedRevision30!=basicDraft.revision):asm32.modified();
        snprintf(out,cap,"%s%s",name,changed?" *":"");
    }
    static const char* cpuLabel43(){
        return !powerOn||!ready?tr("Inactif","Inactive"):mex_is_stopped()?tr("CPU arrete","CPU stopped"):tr("CPU actif","CPU active");
    }
    static void loadedLabel43(char* out,size_t cap){
        const char* name=loadedIdentity43();
        if(ramUncertain32&&lastVerified43[0]&&ready&&powerOn&&strncmp(name,"TUTOR",5))
        snprintf(out,cap,"%s: %s ?",tr("Dernier","Last"),lastVerified43);
        else if(!ramUncertain32&&((asm32.known&&!asm32.matches())||(basicLoadedKnown32&&basicLoadedRevision32!=basicDraft.revision)))
        snprintf(out,cap,"%s (%s)",name,tr("ancienne version","older version"));
        else snprintf(out,cap,"%s",name);
    }
    void context32(char* out,size_t cap){
        char draft[90],loaded[110];
        editorLabel43(draft,sizeof draft);
        loadedLabel43(loaded,sizeof loaded);
        snprintf(out,cap,"%s: %s | %s: %s | %s",tr("Editeur","Editor"),draft,tr("Charge","Loaded"),loaded,cpuLabel43());
    }
    static void drawContextBand43(int x,int y,int w){
        char draft[90],loaded[110],a[110],b[135];
        editorLabel43(draft,sizeof draft);
        loadedLabel43(loaded,sizeof loaded);
        // In a CPU-focused atelier the last edited document is not the executing program.
        if(view==TERM||view==DEBUG){
            rect(x,y,w,25,panel);
            const int split=w*72/100;
            snprintf(b,sizeof b,"%s: %s",tr("Programme charge","Loaded program"),loaded);
            TypeUI::bounded(x+5,y+3,split-10,b,mint,POLICE_16);
            rect(x+split,y+4,1,17,muted);
            TypeUI::bounded(x+split+5,y+3,w-split-10,cpuLabel43(),white,POLICE_16);
            return;
        }
        snprintf(a,sizeof a,"%s: %s",tr("Source","Source"),draft);
        snprintf(b,sizeof b,"%s: %s",tr("Charge","Loaded"),loaded);
        const int left=view==TAPE?w/2:w*40/100,right=view==TAPE?w-left:w*40/100;
        rect(x,y,w,25,panel);
        rect(x+left,y+4,1,17,muted);
        if(view!=TAPE)rect(x+left+right,y+4,1,17,muted);
        TypeUI::bounded(x+5,y+3,left-10,a,amber,POLICE_16);
        TypeUI::bounded(x+left+5,y+3,right-10,b,mint,POLICE_16);
        if(view!=TAPE)TypeUI::bounded(x+left+right+5,y+3,w-left-right-10,cpuLabel43(),white,POLICE_16);
    }
    void drawExtensions36() {
        title(20,65,tr("Peripheriques historiques","Historical peripherals"));
        button(20,110,370,125,tr("Magnetophone / PORT 4","Cassette / PORT 4"));
        button(410,110,370,125,tr("Imprimante / PORT 3","Printer / PORT 3"),panel);
        texte(24,245,tr("Cassette virtuelle existante","Existing virtual tape"),POLICE_18,mint);
        texte(414,245,tr("Centronics : non emule","Centronics: not emulated"),POLICE_18,amber);
        button(20,310,370,60,tr("Carte électronique","Circuit board"));
        button(410,310,370,60,tr("Terminal et commandes","Terminal and commands"));
    }
    static int boardDetail37=-1;
    void drawBoard36() {
        rect(16,65,420,310,black);
        for(int y=0;y<234;++y)memcpy(gfx::fb+(90+y)*800+55,motorolaPhoto+y*336,336*2);
        texte(24,342,"MEX68KECB / MC68000",POLICE_18,mint);
        texte(452,75,"J1 / PORT 3 - Centronics",POLICE_18,white);
        texte(452,115,"J2 / PORT 4 - Cassette",POLICE_18,white);
        texte(452,155,"J3 / PORT 1 - RS232",POLICE_18,white);
        texte(452,195,"J4 / PORT 2 - RS232",POLICE_18,white);
        texte(452,235,"S1 - ABORT",POLICE_18,white);
        texte(452,275,"S2 - RESET",POLICE_18,white);
        static const char* fr[]={
            "Imprimante parallele PI/T","Signal de cassette","Console serie TUTOR","Transfert serie hote","Interruption ABORT","Redemarrage RESET"
        };
        static const char* ee[]={
            "Parallel printer through PI/T","Cassette signal","TUTOR serial console","Host serial transfer","ABORT interrupt","RESET restart"
        };
        TypeUI::bounded(452,320,330,boardDetail37<0?tr("Toucher une ligne de la legende","Tap a legend item"):(en?ee[boardDetail37]:fr[boardDetail37]),amber,POLICE_16);
        if(boardDetail37>=0)rect(442,75+40*boardDetail37,4,22,amber);
        button(20,390,370,48,tr("Extensions","Extensions"));
        button(410,390,370,48,"TUTOR");
    }

#include "AssemblyProcess42_impl.h"
    static bool restartArmed43=false;
    static uint32_t restartAt43=0;
    void draw(){
        if(!Display::ready())return;
        const uint32_t drawStart=micros();
        {
            CpuTask139::Window parallel(cpu139);
            degrade_v(0,0,800,480,rgb(12,26,41),rgb(21,46,61));
            rect(0,0,800,4,rgb(68,173,205));
        }
        if(calibrating){
            title(25,10,tr("Étalonnage : toucher les 5 cibles","Calibration: touch 5 targets"));
            auto p=TouchMath::targets[calIndex];
            anneau(p.x,p.y,16,3,amber);
            trait(p.x-22,p.y,p.x+22,p.y,2,white);
            trait(p.x,p.y-22,p.x,p.y+22,2,white);
        }
        else if(!powerOn){
            drawPower();
        }
        else {
            button(10,6,65,39,"");
            button(725,6,65,39,"");
            for(int i=0;i<3;i++){
                rect(25,14+i*9,5,5,white);
                rect(35,15+i*9,24,3,white);
                rect(744,15+i*8,27,3,white);
            }
            const bool topBand43=view==ASM||view==BASIC||view==FILES;
            const char* screenTitle43=view==ASM?(asmProfile42==0?"Studio ASM / ClownAssembler":asmProfile42==1?"Studio ASM / TUTOR":tr("Studio ASM / Resident","Studio ASM / Resident")):view==TERM&&basicActive()?tr("Studio BASIC - Terminal","Studio BASIC - Terminal"):(en?namesEN[view]:namesFR[view]);
            if(topBand43)TypeUI::label(85,3,630,44,screenTitle43,white,POLICE_30);
            else{
                TypeUI::label(85,3,630,25,screenTitle43,white,POLICE_22);
                if(view!=SETTINGS)drawContextBand43(85,27,630);
            }
            char line[180];
            switch(view){
                case HOME:{
                    CpuTask139::Window parallel(cpu139);
                    // Black equipment stage; RGB565 assets are pre-masked, no runtime alpha blend.
                    rect(0,49,800,329,rgb(0,0,0));
                    for(int y=0;y<234;y++)memcpy(gfx::fb+(65+y)*800+16,motorolaPhoto+y*336,336*2);
                    // Brushed-metal identification plate and enlarged replica controls below PCB.
                    degrade_v(16,305,336,65,rgb(178,184,184),rgb(102,110,113));
                    TypeUI::label(21,306,220,30,"MEX68KECB-82",rgb(15,24,28),POLICE_22);
                    TypeUI::label(21,337,220,26,"MOTOROLA",rgb(25,34,38),POLICE_16);
                    for(int x : {265,322}) {
                        disque(x,325,19,rgb(42,47,50));
                        disque(x,325,15,x==265?red:rgb(88,97,102));
                        anneau(x,325,17,2,rgb(218,222,221));
                    }
                    TypeUI::label(239,345,52,22,"ABORT",black,POLICE_13);
                    TypeUI::label(296,345,52,22,"RESET",black,POLICE_13);
                    drawHomeCrt21();
                    iconButton40(12,378,190,57,"Studio TUTOR",Icons40::Terminal,green);
                    iconButton40(208,378,190,57,"Studio ASM",Icons40::Code,blue);
                    iconButton40(404,378,190,57,"Studio BASIC",Icons40::Basic,blue);
                    iconButton40(600,378,188,57,tr("Cassette","Tape"),Icons40::Folder,panel);
                    break;
                }
                case TERM: drawTerm8();
                break;
                case DEBUG: drawDebugRC3();
                break;
                case MEM: drawMemoryRC3();
                break;
                case ASM: if(freeEditor)drawFreeEditor();
                break;
                case BASIC: drawBasic8();
                break;
                case TAPE: drawTape46();
                break;
                case EXTENSIONS36: drawExtensions36();
                break;
                case BOARD36: drawBoard36();
                break;
                case PROCESS42: drawProcess42();
                break;
                case LEARN: case KNOWLEDGE: case SETTINGS: case MAINTENANCE: drawPages17();
                break;
                case FILES: {
                    CpuTask139::Window parallel(cpu139);
                    if(!SafeSD::mounted){
                        button(24,126,230,54,tr("Monter la carte","Mount card"));
                        TypeUI::bounded(24,203,740,SafeSD::message,amber,POLICE_18);
                        break;
                    }
                    if(editorPicker38){
                        button(14,75,160,40,tr("Parent","Parent"),strcmp(fileFolder,pickerRoot38)?blue:panel);
                        TypeUI::bounded(185,84,590,fileFolder,mint,POLICE_20);
                        for(unsigned i=0;i<entryCount;++i){
                            int y=125+i*44;
                            rect_arrondi(14,y,772,40,5,int(i)==selected?blue:panel);
                            TypeUI::bounded(28,y+9,735,entries[i].name,entries[i].directory?amber:white,POLICE_22);
                            if(entries[i].directory)texte(753,y+9,">",POLICE_22,amber);
                        }
                        if(!entryCount)TypeUI::bounded(25,150,740,tr("Aucun programme dans ce dossier","No programs in this folder"),amber,POLICE_22);
                        button(14,402,180,44,tr("Annuler","Cancel"));
                        button(202,402,110,44,"<",fileSkip?blue:panel);
                        button(320,402,110,44,">",fileMore?blue:panel);
                        button(438,402,348,44,tr("Ouvrir","Open"),selected>=0?green:panel);
                        break;
                    }
                    button(14,75,180,32,tr("Dossier parent","Parent folder"));
                    button(202,75,180,32,tr("Dossiers projet","Project folders"));
                    const char* sortLabel56 = fileSort132==FileSort132::Original ? tr("Tri : SD","Sort: SD") :
                    fileSort132==FileSort132::Size ? tr("Tri : taille","Sort: size") : tr("Tri : nom","Sort: name");
                    button(390,75,192,32,fileMode1321?tr("Dossiers","Folders"):fileSortFallback132?tr("Tri SD (limite)","SD order (limit)"):sortLabel56);
                    button(590,75,196,32,tr("Rechercher","Search"));
                    const char* modeName=fileMode1321==1?tr("Favoris","Favorites"):fileMode1321==2?tr("Recents","Recent"):fileMode1321==3?(searchPartial1321?tr("Recherche partielle","Partial search"):tr("Recherche","Search")):fileFolder;
                    rect_arrondi(14,113,772,31,5,panel);
                    TypeUI::bounded(22,120,752,modeName,amber,POLICE_18);
                    rect_arrondi(14,150,260,244,6,rgb(20,43,59));
                    rect_arrondi(280,150,506,244,6,rgb(20,43,59));
                    texte(22,154,fileMode1321?tr("Chemin selection","Selected path"):tr("Dossiers","Folders"),POLICE_18,mint);
                    texte(291,154,tr("Nom / taille","Name / size"),POLICE_18,mint);
                    for(unsigned i=0;!fileMode1321&&i<fileTreeCount;++i){
                        const char* path=fileTree[i];
                        const char* leaf=strrchr(path,'/');
                        const bool current=!strcmp(path,fileFolder);
                        unsigned depth=0;
                        for(const char* c=path;*c;++c)if(*c=='/'&&c[1])++depth;
                        const int x=22+int(min(depth,4u))*13,y=179+i*30;
                        if(current)rect_arrondi(17,y,254,28,5,rgb(46,102,125));
                        texte(x,y+5,current?"-":">",POLICE_18,amber);
                        TypeUI::bounded(x+17,y+5,263-x-17,depth?leaf+1:"MicroSD",current?white:mint,POLICE_18);
                    }
                    if(fileMode1321 && selected>=0){
                        char path[FileBrowser7::PathSize];
                        if(filePath(unsigned(selected),path)){
                            // Wrap the displayed path at complete UTF-8 characters and measured pixel width.
                            size_t pos=0;
                            for(unsigned row=0;row<7&&path[pos];++row){
                                char part[FileBrowser7::PathSize]{
                                };
                                size_t n=0;
                                while(path[pos+n]){
                                    size_t k=1;
                                    while(path[pos+n+k]&&((unsigned char)path[pos+n+k]&0xc0)==0x80)++k;
                                    if(n+k>=sizeof part)break;
                                    memcpy(part+n,path+pos+n,k);
                                    part[n+k]=0;
                                    if(gfx::largeur_texte(part,POLICE_16)>244){
                                        part[n]=0;
                                        break;
                                    }
                                    n+=k;
                                }
                                if(!n)break;
                                pos+=n;
                                if(row==6&&path[pos]){
                                    // The exact full path remains available to the Web and file operations.
                                    while(n&&(n+3>=sizeof part||gfx::largeur_texte(part,POLICE_16)+gfx::largeur_texte("...",POLICE_16)>244)){
                                        --n;
                                        while(n&&((unsigned char)part[n]&0xc0)==0x80)--n;
                                        part[n]=0;
                                    }
                                    strcat(part,"...");
                                }
                                TypeUI::bounded(22,179+row*30,244,part,mint,POLICE_16);
                            }
                        }
                    }
                    for(unsigned i=0;i<entryCount;i++){
                        int y=179+i*34;
                        rect_arrondi(284,y,498,31,5,int(i)==selected?rgb(46,102,125):panel);
                        texte(291,y+6,entries[i].directory?"DIR":"FILE",POLICE_16,entries[i].directory?amber:mint);
                        TypeUI::bounded(344,y+6,entries[i].directory?425:300,entries[i].name,white,POLICE_18);
                        if(!entries[i].directory){
                            snprintf(line,sizeof line,"%llu B",(unsigned long long)entries[i].bytes);
                            TypeUI::bounded(650,y+6,125,line,mint,POLICE_16);
                        }
                    }
                    if(!entryCount)TypeUI::bounded(291,179,480,tr("Vide / dossier inaccessible","Empty / inaccessible folder"),amber,POLICE_18);
                    const char* sdState=!SafeSD::mounted?tr("SD indisponible","SD unavailable"):SafeSD::captureWriteLocked59()?tr("SD lecture seule","SD read only"):tr("SD disponible","SD available");
                    snprintf(line,sizeof line,"%s | %u-%u%s | %s",sdState,entryCount?unsigned(fileSkip)+1:0,unsigned(fileSkip)+entryCount,fileTreeLimited16?tr(" | limite dossiers"," | folder limit"):"",fileMode1321?workspaceStatus141():"");
                    TypeUI::bounded(20,394,760,line,SafeSD::mounted&&!SafeSD::captureWriteLocked59()?mint:amber,POLICE_13);
                    button(14,411,98,37,fileMode1321?tr("Retour","Back"):tr("Favoris","Favorites"));
                    button(120,411,98,37,"<",fileSkip?blue:panel);
                    button(226,411,98,37,">",fileMore?blue:panel);
                    button(332,411,92,37,tr("Favori +/-","Fav +/-"),selected>=0?blue:panel);
                    button(432,411,170,37,tr("Copier","Copy"),copyAvailable58()?blue:panel);
                    button(610,411,176,37,tr("Ouvrir","Open"),selected>=0?green:panel);
                    break;
                }
                case DIAG:
                {
                    int y=61;
                    auto metric=[&](const char*n,unsigned long v){
                        snprintf(line,sizeof line,"%s: %lu",n,v);
                        texte(14,y,line,POLICE_18,white);
                        y+=26;
                    };
                    metric(tr("RAM interne libre (o)","Internal free B"),heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
                    metric(tr("RAM interne min (o)","Internal min B"),heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
                    metric(tr("DMA libre (o)","DMA free B"),heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA));
                    metric(tr("DMA bloc max (o)","DMA largest B"),heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA));
                    metric(tr("PSRAM libre (o)","PSRAM free B"),heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
                    metric(tr("Cycles CPU/s","CPU cycles/s"),rate);
                    metric(tr("Cause redemarrage","Reset reason"),esp_reset_reason());
                    metric(tr("Erreurs tactile","Touch errors"),Touch::errors());
                    texte(14,y,SafeSD::message,POLICE_18,mint);
                    y+=26;
                    snprintf(line,sizeof line,"Wi-Fi: %s  IP: %s",wifiBoot?"ON":"OFF",radio?WiFi.localIP().toString().c_str():"-");
                    texte(14,y,line,POLICE_18,white);
                    button(8,340,190,46,tr("ETALONNER","CALIBRATE"));
                    button(206,340,190,46,en?"FRANÇAIS":"ENGLISH");
                    button(404,340,190,46,wifiBoot?"WIFI OFF*":"WIFI ON*");
                    button(602,340,190,46,tr("ETEINDRE","POWER OFF"),red);
                    texte(12,425,MEX_IDENTITY,POLICE_16,mint);
                    button(400,420,390,28,tr("Sauvegarde manuelle uniquement","Manual save only"),panel);
                    snprintf(line,sizeof line,"FLASH cfg: %lu MiB / phys: %lu MiB",(unsigned long)(flashConfigured>>20),(unsigned long)(flashPhysical>>20));
                    TypeUI::bounded(400,65,390,line,amber,POLICE_16);
                    snprintf(line,sizeof line,"LCD %s: %lu",Display::scanEventSource(),(unsigned long)Display::scanEvents());
                    TypeUI::bounded(400,94,390,line,mint,POLICE_16);
                    snprintf(line,sizeof line,"FB %s | PPA %lu / CPU %lu",Display::doubleBuffered()?"2":"copy",(unsigned long)Display::acceleratedFrames(),(unsigned long)Display::softwareFrames());
                    TypeUI::bounded(400,190,390,line,mint,POLICE_16);
                    snprintf(line,sizeof line,"Rot %lu us | LCD %lu us | Sync err %lu",(unsigned long)resources.rotation.last,(unsigned long)resources.transfer.last,(unsigned long)Display::synchronizationFailures());
                    TypeUI::bounded(400,216,390,line,mint,POLICE_16);
                    snprintf(line,sizeof line,"Partial %lu | pixels %lu",(unsigned long)Display::partialFrames(),(unsigned long)Display::lastRotatedPixels());
                    TypeUI::bounded(400,242,390,line,mint,POLICE_16);
                    snprintf(line,sizeof line,"JEDEC %06lX | %s",(unsigned long)flashJedec,flashReport.status());
                    TypeUI::bounded(400,268,390,line,mint,POLICE_16);
                    snprintf(line,sizeof line,"DMA done %lu | PPA err %lu | BL err %lu",(unsigned long)Display::dmaCompletions(),(unsigned long)Display::ppaFailures(),(unsigned long)Display::backlightFailures());
                    TypeUI::bounded(400,294,390,line,mint,POLICE_16);
                    snprintf(line,sizeof line,"Loop %lu / peak %lu us",(unsigned long)perf138.period.last,(unsigned long)perf138.period.peak);
                    TypeUI::bounded(400,317,390,line,mint,POLICE_16);
                    snprintf(line,sizeof line,"Workspace: %s",workspaceStatus141());
                    TypeUI::bounded(14,316,375,line,mint,POLICE_16);
                    snprintf(line,sizeof line,"CPU %d/%d | %s",cpu139.uiCore(),cpuActualCore139,
                    cpu139.active()?qualification14.affinity(true):cpu139.status());
                    TypeUI::bounded(400,110,390,line,mint,POLICE_16);
                    snprintf(line,sizeof line,"DEBUG %lu ms",(unsigned long)debugRefreshMs);
                    button(400,130,390,45,line);
                    snprintf(line,sizeof line,"LCD sent=%lu skip=%lu fail=%lu | PPA %s | * Reboot",(unsigned long)resources.sent,(unsigned long)resources.skipped,(unsigned long)resources.failed,(ppa && Display::ppaAvailable())?"ON":"CPU");
                    texte(12,395,line,POLICE_18,amber);
                }
                break;
                default:break;
            }
            if(view!=DEBUG||editActive()){
                rect(0,450,800,30,panel);
                TypeUI::bounded(8,452,570,message,amber,POLICE_18);
            }
            if(topBand43)drawContextBand43(8,48,784);
            if(editKind>=0)drawEditRC3();
            if((view==FILES&&(studioModal==16||studioModal==17||studioModal==19||(studioModal>=21&&studioModal<=25)))||(view==BASIC&&(studioModal==18||studioModal==26||studioModal==28)))drawStudioModal();
            if(view!=DEBUG){
                rect(0,450,800,30,panel);
                if(saveStage43){
                    const char* phase=saveStage43==100?tr("Enregistre et verifie","Saved and verified"):saveStage43==101?tr("Echec de sauvegarde","Save failed"):saveStage43==80?tr("Verification","Verifying"):tr("Enregistrement SD","Saving to SD");
                    rect_arrondi(8,454,244,22,4,studioDark);
                    if(saveStage43<=100)rect(10,456,int(saveStage43)*240/100,18,green);
                    TypeUI::bounded(262,453,346,phase,saveStage43==101?red:white,POLICE_16);
                }
                else if(view!=TAPE||(message[0]&&(uint32_t(millis()-noticeAt462)<5000u||(k46&&k46->confirmOp))))TypeUI::bounded(8,453,view==TAPE?784:600,message,amber,POLICE_18);
                if(view==SETTINGS&&settingsFamily462==6&&!settingsPage18){
                    rect_arrondi(620,450,174,29,5,red);
                    TypeUI::label(620,450,174,29,tr("Relancer ESP32","Restart ESP32"),white,POLICE_16);
                }
            }

            if(slide)drawerRC45(slideSide,slide);

        }
        if(!calibrating&&!powerOn&&!offAt&&!seq.pending){
            rect_arrondi(620,450,174,29,5,red);
            TypeUI::label(620,450,174,29,tr("Relancer ESP32","Restart ESP32"),white,POLICE_16);
        }
        if(restartArmed43&&!calibrating){
            rect_arrondi(90,110,620,245,8,studioDark);
            rect_arrondi(90,110,620,45,8,red);
            TypeUI::label(90,110,620,45,tr("Redemarrer l'ESP32-P4 ?","Restart the ESP32-P4?"),white,POLICE_22);
            TypeUI::bounded(115,172,570,tr("Les modifications non enregistrees seront perdues.","Unsaved changes will be lost."),amber,POLICE_20);
            TypeUI::bounded(115,208,570,tr("Le moniteur et le Wi-Fi redemarreront.","Monitor and Wi-Fi will restart."),white,POLICE_18);
            button(115,270,270,60,tr("Annuler","Cancel"),blue);
            button(415,270,270,60,tr("Redemarrer","Restart"),red);
        }
        captureDraw59();
        const bool dedup=!refreshAfterFlash29 && ResourceDiag43::deduplicate(true,calibrating,seq.pending,offAt!=0,
        (menu&&slide<320)||(!menu&&slide>0));
        uint32_t rot=0,tx=0;
        bool shown;
        {
            CpuTask139::Window parallel(cpu139);
            shown=Display::present(ppa,rot,tx,dedup);
        }
        if (refreshAfterFlash29 && shown) {
            refreshAfterFlash29 = false;
            Serial.printf("[FLASH29] post_write_frame=OK dma=%lu\n", (unsigned long)Display::dmaCompletions());
        }
        resources.frame(shown,Display::ready(),rot,tx);
        resources.draw.add(micros()-drawStart);
        if(firstFrameAfterView){
            Serial.printf("[VIEW43] first %s sent=%u ready=%u draw_us=%lu rot_us=%lu dmaWait_us=%lu\n",
            viewId(view),unsigned(shown),unsigned(Display::ready()),(unsigned long)resources.draw.last,
            (unsigned long)rot,(unsigned long)tx);
            firstFrameAfterView=false;
        }
        if(shown&&seq.pending)seq.presented(millis());
        dirty=false;
    }
    static void off(bool discardBasic){
        if(!powerOn)return;
        if(!discardBasic&&(basicSending||basicWaitTutor38||captureReady47||tape46Busy())){
            notice(tr("Terminer ou annuler le transfert","Finish or cancel transfer"));
            return;
        }
        if(!discardBasic&&(basicActive()||protectedObject52())){
            requestTransition50(Transition50::PowerOff);
            return;
        }
        port2Close15();
        tape46Stop(false);
        basicCancel("BASIC transfer cancelled by POWER OFF");
        powerTrace("OFF_REQUEST");
        if(ready)mex_pause();
        // semantics: virtual OFF never performs a synchronous FFat write.
        if(freeEditor && studioRecord && studioStore.mounted){
            StudioDraft42::pack(*studioRecord,*freeEditor);
            studioObserved=StudioDraft42::contentChecksum(*studioRecord);
        }
        cancelDraft55();
        studioModal=0;
        powerOn=false;
        seq.cancel();
        menu=slide=0;
        editKind=-1;
        offAt=millis();
        if(!offAt)offAt=1;
        powerChangedAt=offAt;
        dirty=true;
        powerTrace(studioObserved!=studioSaved?"OFF_NO_SAVE_PENDING":"OFF_NO_SAVE_CLEAN");
    }
    void saveSetting(){
        if(pref.begin("mex-p4",false)){
            pref.putBool("en",en);
            pref.putBool("wifi",wifiBoot);
            pref.end();
        }
    }
    void calibrate(){
        calibrating=true;
        calIndex=0;
        menu=slide=0;
        dirty=true;
    }
    void cpuToggle(){
        if(ready){
            if(mex_is_stopped()){
                captureDebugBefore();
                debugCompare=mex_resume();
            }
            else mex_pause();
        }
    }
    void fileOpenTFT() {
        if(selected<0||unsigned(selected)>=entryCount)return;
        if(entries[selected].directory){
            fileEnter(selected);
            return;
        }
        const auto kind=selectedKind();
        replaceFileRevision56=fileRevision;
        replaceIndex56=selected;
        replaceAsmRevision56=asm32.revision;
        replaceBasicRevision56=basicDraft.revision;
        if(editorPicker38){
            char path[FileBrowser7::PathSize];
            const size_t n=strlen(pickerRoot38);
            if(!filePath(selected,path)||strncmp(path,pickerRoot38,n)||path[n]!='/'){
                notice(tr("Dossier hors espace de travail","Outside workspace"));
                return;
            }
        }
        if(editorPicker38&&kind!=(editorPicker38==1?FileBrowser7::Asm:FileBrowser7::Basic)){
            notice(tr("Type de fichier incorrect","Wrong file type"));
            return;
        }
        if(kind==FileBrowser7::Asm){
            if(freeEditor&&freeEditor->length()&&asm32.modified()&&asm32.revision!=1)openEdit(EDIT_REPLACE);
            else openSelected(true);
        }
        else if(kind==FileBrowser7::Basic){
            if(basicDraft.lines()&&(!basicSavedKnown30||basicSavedRevision30!=basicDraft.revision))openEdit(EDIT_REPLACE);
            else openSelected(true);
        }
        else if(kind==FileBrowser7::S19)openEdit(EDIT_REPLACE);
        else if(kind==FileBrowser7::Bin){
            if(entries[selected].bytes<2||entries[selected].bytes>BinLimit52){
                notice(tr("BIN : 2 octets a 10 Kio","BIN: 2 bytes to 10 KiB"));
                return;
            }
            if(!filePath(unsigned(selected),binFilePath57))return;
            binBase52=0;
            binFileRevision52=fileRevision;
            binFileIndex57=selected;
            binFileSize57=entries[selected].bytes;
            openEdit(EDIT_BIN_BASE52);
        }
        else openSelected();
    }
    void fileLibraryTFT(){
        setView(ASM);
        if(view==ASM)studioLibrary(false);
    }
    bool toggleSD16(){
        if(tape46Busy()||!powerOn||basicSending||basicWaitTutor38||(ready&&!mex_is_stopped())||TapeAudio9::playing){
            notice(tr("STOP CPU / cassette requis","STOP CPU / tape required"));
            return false;
        }
        bool ok=true;
        if(SafeSD::mounted)SafeSD::unmount();
        else ok=SafeSD::mount();
        fileMode1321=0;
        fileSkip=0;
        fileTreeTop16=0;
        listFiles();
        notice(SafeSD::message);
        return ok;
    }
    bool fileInfo24() {
        if (!sdGuard1322()) {
            notice(tr("SD montee et STOP requis", "Mounted SD and STOP required"));
            return false;
        }
        uint64_t freeBytes=0;
        const bool spaceOk=SafeSD::space24(freeBytes);
        unsigned bytes=0;
        const uint32_t start=micros();
        const bool readOk=SafeSD::readProbe24(reinterpret_cast<uint8_t*>(textBuffer),65536,bytes);
        const uint32_t elapsed=micros()-start;
        char space[32], speed[32], result[140];
        if (spaceOk) snprintf(space,sizeof space,"%llu MiB",(unsigned long long)(freeBytes>>20));
        else snprintf(space,sizeof space,"%s",tr("inconnu","unknown"));
        if (readOk && elapsed) snprintf(speed,sizeof speed,"%llu KiB/s",(unsigned long long)(uint64_t(bytes)*1000000u/elapsed/1024u));
        else snprintf(speed,sizeof speed,"%s",tr("inconnu","unknown"));
        snprintf(result,sizeof result,"SD %s %s | %s %s",tr("libre","free"),space,tr("lecture","read"),speed);
        Serial.printf("[SD24] space_ok=%u free=%llu probe_ok=%u bytes=%u us=%lu\n",unsigned(spaceOk),(unsigned long long)freeBytes,unsigned(readOk),bytes,(unsigned long)elapsed);
        notice(result);
        return spaceOk || readOk;
    }
    // No new SD writes. Every operation delegates to the existing guards.
    void menuActionRC45(NavRC45::Action action) {
        using A=NavRC45::Action;
        const int dest=NavRC45::destination(action);
        if(dest>=0) {
            if(dest==TERM){
                requestTutor47();
                return;
            }
            if(dest==LEARN){
                learnHome47();
                return;
            }
            setView(View(dest));
            if(view==FILES)listFiles();
            return;
        }
        switch(action) {
            case A::SettingsBack462: if(settingsPage18)settingsPage18=0;
            else if(settingsFamily462)settingsFamily462=0;
            else setView(HOME);
            break;
            case A::WifiPage: setView(SETTINGS);
            settingsPage18=1;
            break;
            case A::NavigationPage: setView(SETTINGS);
            settingsPage18=2;
            break;
            case A::RomPage: setView(SETTINGS);
            settingsPage18=3;
            break;
            case A::ResourcePage: setView(SETTINGS);
            settingsPage18=4;
            break;
            case A::Autosave: autosaveToggle18();
            break;
            case A::MarkLcd: markLcd18();
            break;
            case A::TermFirst: termOffset=int(termScrollMax18());
            break;
            case A::TermLast: termOffset=0;
            break;
            case A::LessonPrev: lessonMove17(-1);
            break;
            case A::LessonNext: lessonMove17(1);
            break;
            case A::LessonOpen: lessonOpen17();
            break;
            case A::LessonCheck: if(view==DEBUG)academyCheck136();
            else academyCheck136(int(lesson17));
            break;
            case A::CheckpointSave: checkpointSave17();
            break;
            case A::CheckpointRestore: if(basicActive()||protectedObject52())checkpointRequest51();
            else checkpointRestore17(false);
            break;
            case A::StepOut23: if(ready&&mex_is_stopped()){
                stepOutMode26=0;
                openEdit(EDIT_STEP_OUT23);
            }
            else notice(tr("Arreter le CPU","STOP required"));
            break;
            case A::Reset: if(basicActive()||protectedObject52())requestReset49();
            else if(view==TERM)termReset18();
            else resetTutor();
            break;
            case A::CpuToggle: cpuToggle();
            break;
            case A::Calibrate: calibrate();
            break;
            case A::PowerOff: off();
            break;
            case A::Keyboard: keyboard=!keyboard;
            break;
            case A::TermMode40: toggleTermMode31();
            break;
            case A::EditorTools40: editorMenu34=true;
            editorContext34=false;
            break;
            case A::TutorHelp: termHelp=!termHelp;
            break;
            case A::BasicHelp39: termHelp=!termHelp;
            break;
            case A::ReturnTutor39: requestTutor47();
            break;
            case A::OpenBasicTape47: openTape46(true,false);
            break;
            case A::SaveBasicTape47: requestBasicSave47();
            break;
            case A::LearnHome47: learnHome47();
            break;
            case A::NewAsm: studioDialog(1);
            strcpy(studioInput,"PROGRAM.ASM");
            break;
            case A::SaveFlash: saveDialog1322(false);
            break;
            case A::SearchLibrary: studioDialog(3);
            break;
            case A::PcSource: debugSource();
            break;
            case A::AtlasPc45: atlasCurrent45();
            break;
            case A::Select: if(view==BASIC){
                if(auto* e=syncBasicEditor34())editorSelect34(*e);
            }
            else if(freeEditor)editorSelect34(*freeEditor);
            break;
            case A::Copy: if(view==BASIC){
                if(auto* e=syncBasicEditor34())notice(e->copy()?tr("Copie effectuee","Copied"):tr("Selection requise","Select first"));
                break;
            }
            if(freeEditor)notice(freeEditor->copy()?tr("Copie effectuee","Copied"):tr("Sélection requise","Select first"));
            break;
            case A::Cut: if(view==BASIC){
                if(auto* e=syncBasicEditor34())basicChanged34(e->cut());
                break;
            }
            if(freeEditor)freeChanged(freeEditor->cut());
            break;
            case A::Paste: if(view==BASIC){
                if(auto* e=syncBasicEditor34())basicChanged34(e->paste());
                break;
            }
            if(freeEditor)freeChanged(freeEditor->paste());
            break;
            case A::StopCpu: if(ready&&!basicSending)mex_pause();
            else if(basicSending)notice(tr("Transfert BASIC actif","BASIC transfer active"));
            break;
            case A::SaveSd: saveDialog1322(false);
            break;
            case A::Trace: if(ready){
                tracePage=0;
                openEdit(EDIT_TRACE);
            }
            break;
            case A::Watch: if(ready)openEdit(EDIT_WATCH);
            break;
            case A::Stack: if(ready)openEdit(EDIT_STACK);
            break;
            case A::Irq: if(ready)openEdit(EDIT_IRQ);
            break;
            case A::PcMemory: case A::SpMemory:
            if (ready) {
                const unsigned address=mex_reg(action==A::PcMemory?MEX_PC:MEX_A7);
                if (view==DEBUG) {
                    debugMemoryJump20(address);
                    debugPage9=2;
                }
                else memoryJump(address);
            }
            break;
            case A::RomStart: memoryJump(0x8000);
            break;
            case A::RamStart: memoryJump(0x1400);
            break;
            case A::Columns: memExplorer.setColumns(memExplorer.columns==16?8:16);
            mem=memExplorer.clamp(mem);
            break;
            case A::PrevPage: scrollMem(-int(MemoryExplorer52::State::Rows));
            break;
            case A::NextPage: scrollMem(MemoryExplorer52::State::Rows);
            break;
            case A::NewBasic: basicReplace55(DraftAction55::NewBasic);
            break;
            case A::StartBasic: if(view==BASIC)basicPanel30=7;
            else startBasic();
            break;
            case A::BasicFiles: openEditorFiles38(true,false);
            break;
            case A::OpenSd46: openEditorFiles38(view==BASIC||(view==TAPE&&k46&&k46->filter==1),false);
            break;
            case A::SaveBasic: saveDialog1322(true);
            break;
            case A::RecoverSource28: studioDialog(26);
            break;
            case A::Root: fileRoot(4);
            break;
            case A::Parent: fileParent();
            break;
            case A::Refresh: listFiles();
            break;
            case A::Sort: if(fileMode1321)fileModeGo1321(0);
            else fileSetSort132((unsigned(fileSort132)+1)%3);
            break;
            case A::Recent: fileModeGo1321(2);
            break;
            case A::Favorites: fileModeGo1321(1);
            break;
            case A::Search: studioDialog(16);
            snprintf(studioInput,sizeof studioInput,"%s",searchQuery1321);
            break;
            case A::OpenFile: fileOpenTFT();
            break;
            case A::FlashLibrary: fileLibraryTFT();
            break;
            case A::MountToggle: toggleSD16();
            break;
            case A::ManageFiles26: manageRevision26=fileRevision;
            studioDialog(21);
            break;
            case A::FileInfo24: fileInfo24();
            break;
            case A::SerialReport24: resourceReport("MANUAL24");
            notice(tr("Rapport serie | 115200 bauds","Serial report | 115200 baud"));
            break;
            case A::Language: en=!en;
            saveSetting();
            break;
            case A::WifiBoot: wifiBoot=!wifiBoot;
            saveSetting();
            notice(tr("Wi-Fi enregistre ; relancer ESP32","Wi-Fi setting saved; reboot ESP32"));
            break;
            case A::TapeFiles: setView(FILES);
            fileRoot(3);
            break;
            case A::StopTape: tape46CommandKey(3);
            break;
            case A::TapeRange46: tape46OpenRange();
            break;
            case A::TutorSave46: openTutorTape461(true);
            break;
            case A::TutorLoad46: openTutorTape461(false);
            break;
            case A::TapeHelp461: tape46Help();
            break;
            case A::HelpHub461: if(view==TAPE)tape46Help();
            else helpRC3();
            break;
            default: break;
        }
        dirty=true;
    }
    static void restart50(bool discardBasic){
        if(localSave43||tape46Busy()||basicSending||basicWaitTutor38||captureReady47){
            notice(tr("Sauvegarde ou transfert en cours","Save or transfer in progress"));
            return;
        }
        if(!discardBasic&&(basicActive()||protectedObject52())){
            requestTransition50(Transition50::Restart);
            return;
        }
        tape46Stop(false);
        basicCancel("ESP32 restart");
        if(ready)mex_pause();
        ESP.restart();
    }
    void tap(int x,int y){
        if(captureOverlay59&&Capture59::hit(x,y)){
            captureTake59();
            return;
        }
        if(restartArmed43){
            if(y>=270&&y<330&&x>=415&&x<685){
                restartArmed43=false;
                restart50();
            }
            restartArmed43=false;
            dirty=true;
            return;
        }
        if(!calibrating&&!menu&&!slide&&!offAt&&!seq.pending&&((view==SETTINGS&&settingsFamily462==6&&!settingsPage18)||!powerOn)&&x>=620&&y>=450){
            restartArmed43=true;
            restartAt43=millis();
            dirty=true;
            return;
        }
        if(!powerOn){
            if(!offAt&&PowerMotorola::switchHit(x,y)){
                if(seq.pending)seq.cancel();
                else seq.begin(millis());
                dirty=true;
            }
            return;
        }
        if(editKind>=0){
            editTapRC3(x,y);
            dirty=true;
            return;
        }
        if((view==ASM||(view==BASIC&&(studioModal==18||studioModal==26||studioModal==28))||(view==FILES&&(studioModal==16||studioModal==17||studioModal==19||(studioModal>=21&&studioModal<=25))))&&studioModal&&!menu&&!slide){
            studioModalTap(x,y);
            dirty=true;
            return;
        }
        // Accept the next header tap even while a drawer is closing.
        if(!menu&&slide){
            const int side=NavRC45::headerSide(x,y);
            if(side){
                menu=side;
                if(slideSide!=side)slide=0;
                dirty=true;
            }
            return;
        }
        // The header and menu hit rectangles must match the painted controls.
        if(y<48&&!menu){
            const int side=NavRC45::headerSide(x,y);
            if(side)menu=side;

            dirty=true;
            return;
        }
        if(menu){
            const int side=NavRC45::headerSide(x,y);
            if(side && side!=menu){
                menu=side;
                slide=0;
                dirty=true;
                return;
            }
            if(slide!=320)return;
            const int local=x-(menu==2?480:0);
            if(local<0||local>=320||(local>=252&&y<65)){
                menu=0;
                dirty=true;
                return;
            }
            if(menu==1&&y>=8&&y<65&&local>=166&&local<246){
                if(view==TAPE){
                    menu=slide=0;
                    tape46Help();
                }
                else if(view==TERM){
                    menu=slide=0;
                    termHelp=!termHelp;
                }
                else helpRC3();
                dirty=true;
                return;
            }
            const auto items=currentMenu39(menu==2);
            const int row=NavRC45::hit(local,y,items);
            if(row>=0){
                menu=slide=0;
                menuActionRC45(items.items[row].action);
            }
            dirty=true;
            return;
        }
        switch(view){
            case HOME:
            if(y>=378&&y<435){
                if(x<202){
                    requestTutor47();
                }
                else setView(x<202?TERM:x<400?ASM:x<598?BASIC:TAPE);
            }
            else if(x>=239&&x<293&&y>=305&&y<370)abortBoard43();
            else if(x>=295&&x<350&&y>=305&&y<370)requestReset49();
            else if(x>=HomeCrt21::X+35&&x<HomeCrt21::X+310&&y>=HomeCrt21::Y+70&&y<HomeCrt21::Y+265){
                requestTutor47();
            }
            break;
            case PROCESS42: tapProcess42(x,y);
            break;
            case TERM:tapTerm8(x,y);
            break;
            case DEBUG:debugTapRC3(x,y);
            break;
            case MEM:memoryTapRC3(x,y);
            break;
            case BASIC:tapBasic8(x,y);
            break;
            case TAPE:tapTape46(x,y);
            break;
            case EXTENSIONS36:
            if(y>=110&&y<235){
                if(x<400)setView(TAPE);
                else notice(tr("Imprimante non emulee : PORT 3 Centronics","Printer not emulated: PORT 3 Centronics"));
            }
            else if(y>=310&&y<370){
                if(x<400)setView(BOARD36);
                else {
                    setView(TERM);
                    termHelp=true;
                }
            }
            break;
            case BOARD36: if(y>=390&&y<438)setView(x<400?EXTENSIONS36:TERM);
            else if(x>=452&&y>=65&&y<305){
                boardDetail37=(y-65)/40;
                dirty=true;
            }
            break;
            case LEARN: case KNOWLEDGE: case SETTINGS: case MAINTENANCE: tapPages17(x,y);
            break;
            case FILES:
            if(!SafeSD::mounted){
                if(y>=126&&y<180&&x>=24&&x<254)menuActionRC45(NavRC45::Action::MountToggle);
                break;
            }
            if(editorPicker38){
                if(y>=75&&y<115&&x<174)fileParent();
                else if(y>=125&&y<389){
                    int i=(y-125)/44;
                    if(i<int(entryCount)){
                        if(entries[i].directory)fileEnter(i);
                        else{
                            bool twice=selected==i&&millis()-fileTapAt<700;
                            selected=i;
                            fileTapAt=millis();
                            if(twice)fileOpenTFT();
                        }
                    }
                }
                else if(y>=402&&y<446){
                    if(x<194)setView(editorPicker38==1?ASM:BASIC);
                    else if(x<312)filePage(false);
                    else if(x<430)filePage(true);
                    else fileOpenTFT();
                }
                break;
            }
            if(y>=75&&y<107){
                if(x>=14&&x<194)fileParent();
                else if(x>=202&&x<382)fileRoot(4);
                else if(x>=390&&x<582)menuActionRC45(NavRC45::Action::Sort);
                else if(x>=590&&x<786)menuActionRC45(NavRC45::Action::Search);
            }
            else if(y>=179&&y<389){
                if(x<275){
                    if(!fileMode1321)fileTreeGo((y-179)/30);
                    break;
                }
                int i=(y-179)/34;
                if(i<int(entryCount)){
                    if(entries[i].directory){
                        fileEnter(unsigned(i));
                        break;
                    }
                    const bool second=selected==i&&millis()-fileTapAt<700;
                    selected=i;
                    fileTapAt=millis();
                    if(second)fileOpenTFT();
                }
            }
            else if(y>=411&&y<448){
                if(x>=14&&x<112)fileModeGo1321(fileMode1321?0:1);
                else if(x>=120&&x<218)filePage(false);
                else if(x>=226&&x<324)filePage(true);
                else if(x>=332&&x<424&&selected>=0)fileFavorite1321(unsigned(selected));
                else if(x>=432&&x<602&&copyAvailable58()){
                    char path[FileBrowser7::PathSize];
                    if(filePath(unsigned(selected),path)){
                        const auto kind=selectedKind();
                        const bool source=SafeSource1322::source(path,kind==FileBrowser7::Basic);
                        studioDialog(source?17:19);
                    }
                }
                else if(x>=610&&x<786)fileOpenTFT();
            }
            break;
            case ASM:if(freeEditor)freeTap(x,y);
            break;
            case DIAG:if(x>=400&&y>=130&&y<175){
                debugRefreshMs=debugRefreshMs==250?500:debugRefreshMs==500?1000:250;
                Serial.printf("[LCD52] debug_ms=%lu\n",(unsigned long)debugRefreshMs);
                dirty=true;
            }
            else if(x>=400&&y>=420&&y<448){
                autosaveToggle18();
            }
            else if(y>=340&&y<386){
                if(x<200)calibrate();
                else if(x<400){
                    en=!en;
                    saveSetting();
                }
                else if(x<600){
                    wifiBoot=!wifiBoot;
                    saveSetting();
                    notice(tr("Wi-Fi enregistre ; relancer ESP32","Wi-Fi setting saved; reboot ESP32"));
                }
                else off();
            }
            break;
            default:break;
        }
        dirty=true;
    }
    // Use exactly the same gesture recognizer and text geometry in both studios.
    FreeTextEditor* touchEditor34(){
        if(!powerOn||calibrating||restartArmed43||editActive()||studioModal||menu||slide||editorMenu34)return nullptr;
        if(view==ASM)return freeEditor;
        if(view==BASIC&&!basicPanel30)return syncBasicEditor34();
        return nullptr;
    }
    void touchTick(){
        auto s=Touch::poll();
        static bool tapeVolumeDrag46=false;
        if(tapeVolumeDrag46){
            if(view!=TAPE||s.cancel||!s.down||s.count!=1){
                tapeVolumeDrag46=false;
                pressed=false;
                touchCanceled=true;
                return;
            }
            auto p=TouchMath::map(cal,s.raw);
            tape46Volume(p.x);
            return;
        }
        if(!pressed&&s.down&&s.count==1&&!s.cancel&&powerOn&&view==TAPE&&!menu&&!slide&&!restartArmed43&&!calibrating&&TouchMath::valid(cal)&&k46&&!k46->dialog){
            auto p=TouchMath::map(cal,s.raw);
            if(tape46VolumeHit(p.x,p.y)){
                tapeVolumeDrag46=true;
                tape46Volume(p.x);
                return;
            }
        }
        static bool pinch=false, pinchAllowed=false;
        static int pinchDistance=0;
        static FreeTextEditor* pinchEditor=nullptr;
        if(s.down&&s.count==2&&!s.cancel){
            pressed=false;
            touchCanceled=true;
            if(!pinch){
                pinch=true;
                pinchEditor=TouchMath::valid(cal)?touchEditor34():nullptr;
                pinchAllowed=pinchEditor!=nullptr;
                pinchDistance=0;
            }
            if(pinchAllowed){
                auto* e=touchEditor34();
                if(e!=pinchEditor){
                    pinchAllowed=false;
                    return;
                }
                auto a=TouchMath::map(cal,s.raw),b=TouchMath::map(cal,s.second);
                if(!pinchDistance&&(!EditorLayout34::textHit(a.x,a.y,e->keyboard)||!EditorLayout34::textHit(b.x,b.y,e->keyboard))){
                    pinchAllowed=false;
                    return;
                }
                int d=TouchMath::dist2(a,b);
                if(!pinchDistance)pinchDistance=max(144,d);
                else if(d>pinchDistance*1.49f){
                    editorPinchZoom34(*e,1,(a.x+b.x)/2,(a.y+b.y)/2);
                    pinchDistance=d;
                }
                else if(d>=144&&d<pinchDistance/1.49f){
                    editorPinchZoom34(*e,-1,(a.x+b.x)/2,(a.y+b.y)/2);
                    pinchDistance=d;
                }
            }
            return;
        }
        if(pinch){
            if(s.down&&!s.cancel)return;
            pinch=pinchAllowed=false;
            pinchEditor=nullptr;
            pressed=false;
            touchCanceled=true;
            return;
        }
        if(s.cancel){
            pressed=false;
            touchCanceled=true;
            return;
        }
        if(s.down){
            if(!pressed){
                start=s.raw;
                touchStartAt=millis();
                pressed=true;
                touchCanceled=s.count!=1;
            }
            raw=s.raw;
            if(s.count!=1)touchCanceled=true;
            return;
        }
        if(!pressed)return;
        pressed=false;
        if(touchCanceled)return;
        if(calibrating){
            calibrationPoints[calIndex++]=raw;
            if(calIndex==5){
                TouchMath::Calibration candidate;
                if(TouchMath::fit(calibrationPoints,candidate)){
                    cal=candidate;
                    calibrating=false;
                    if(pref.begin("mex-p4",false)){
                        pref.putBytes("cal",&cal,sizeof cal);
                        pref.end();
                    }
                }
                else calIndex=0;
            }
            dirty=true;
            return;
        }
        if(!TouchMath::valid(cal))return;
        auto a=TouchMath::map(cal,start),b=TouchMath::map(cal,raw);
        int dx=b.x-a.x,dy=b.y-a.y;
        if(captureOverlay59&&Capture59::hit(a.x,a.y)){
            const bool accepted=Capture59::gesture(a.x,a.y,b.x,b.y);
            Serial.printf("[CAP59R4] touch start=%d,%d end=%d,%d accepted=%u\n",a.x,a.y,b.x,b.y,unsigned(accepted));
            if(accepted)captureTake59();
            return;
        }
        if(restartArmed43){
            if(abs(dx)<35&&abs(dy)<35)tap(b.x,b.y);
            return;
        }
        const int header=NavRC45::headerTap(a.x,a.y,b.x,b.y);
        // Capture the original corner rather than an adjacent button after finger drift.
        if(powerOn&&!editActive()&&!studioModal&&header&&(!menu||header!=menu)){
            tap(a.x,a.y);
            return;
        }
        // An unrelated tap that ends over the camera must not trigger a capture.
        if(captureOverlay59&&Capture59::hit(b.x,b.y))return;
        // Text gestures are handled before drawer edge swipes. A scroll/pinch never opens the keyboard.
        if(auto* e=touchEditor34()){
            if(a.x>=18&&a.x<=782&&EditorLayout34::textHit(a.x,a.y,e->keyboard)){
                if(abs(dy)>30&&abs(dx)<70){
                    editorScroll34(*e,-dy/editorPitch34(*e));
                    return;
                }
                if(abs(dx)>24&&abs(dx)>2*abs(dy)){
                    int limit=editorMaxLeft34(*e);
                    e->left=unsigned(max(0,min(limit,int(e->left)-dx/editorCell34(*e))));
                    dirty=true;
                    return;
                }
                if(abs(dx)<35&&abs(dy)<35){
                    // Capture the original text position, not a key under the release point.
                    editorTouch34(*e,a.x,a.y,millis()-touchStartAt>=650);
                    return;
                }
                return;
            }
        }
        if(powerOn&&!editActive()&&!studioModal&&!menu&&a.x<18&&dx>80&&abs(dy)<70){
            menu=1;
            dirty=true;
        }
        else if(powerOn&&!editActive()&&!studioModal&&!menu&&a.x>782&&dx<-80&&abs(dy)<70){
            menu=2;
            dirty=true;
        }
        else if(menu&&((menu==1&&dx<-80)||(menu==2&&dx>80))){
            menu=0;
            dirty=true;
        }
        else if(powerOn&&!editActive()&&!studioModal&&!menu&&pageGestures18&&abs(dx)>100&&abs(dy)<65&&a.y<50){
            setView(View(NavRC45::next(unsigned(view),dx<0?1:-1)));
            if(view==FILES)listFiles();
        }
        else if(powerOn&&!editActive()&&!menu&&view==DEBUG&&abs(dy)>30&&abs(dx)<70&&(debugPage9==2&&a.y>=200&&a.y<416)){
            scrollMem(-dy/(debugPage9==2?54:StudioRC3::SummaryDumpPitch));
            dirty=true;
        }
        else if(powerOn&&!editActive()&&!menu&&view==DEBUG&&abs(dy)>30&&abs(dx)<70&&(debugPage9==1&&a.y>=195&&a.y<423)){
            scrollDis(-dy/(debugPage9==1?38:StudioRC3::SummaryCodePitch));
            dirty=true;
        }
        else if(powerOn&&!editActive()&&!menu&&view==MEM&&a.y>=130&&a.y<418&&abs(dy)>30&&abs(dx)<70){
            scrollMem(-dy/31);
            dirty=true;
        }
        else if(powerOn&&!editActive()&&!menu&&!studioModal&&view==FILES&&a.y>=179&&a.y<389&&abs(dy)>30&&abs(dx)<70){
            const int rows=dy>0?-((dy+17)/30):((-dy+17)/30);
            if(a.x<275)scrollTree16(rows);
            else fileScroll16(rows);
        }
        else if(powerOn&&!menu&&view==TERM&&abs(dy)>45&&abs(dx)<70){
            termScroll18(dy/19);
        }
        else if(abs(dx)<35&&abs(dy)<35){
            if(powerOn&&ready&&!menu&&!slide&&!editActive()&&view==DEBUG&&mex_is_stopped()&&(debugPage9==1&&b.x>=14&&b.x<785&&b.y>=195&&b.y<423&&(b.y-195)%38<36)&&millis()-touchStartAt>=650){
                openEdit(EDIT_DIS_DETAIL,disRows[debugPage9==1?(b.y-195)/38:(b.y-StudioRC3::SummaryCodeY)/StudioRC3::SummaryCodePitch]);
            }
            else tap(b.x,b.y);
        }
    }
#include "CheckpointWeb19_impl.h"
#include "StudioWebRC3_impl.h"
}
static void dmaReport39(const char* stage) {
    Serial.printf("[DMA39] %s free=%lu largest=%lu radio=%u recovery=%u\n",stage,
    (unsigned long)heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA),
    (unsigned long)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA),
    unsigned(radio),unsigned(wifiRecovery39));
}
void mexP4Setup(){
    Serial.begin(115200);
    Serial.println(MEX_IDENTITY " | SD explicit saves / NEVER FORMAT");
    reportFlashSize();
    if(pref.begin("mex-p4",true)){
        en=pref.getBool("en",false);
        wifiBoot=pref.getBool("wifi",false);
        uint8_t z=2;
        if(pref.getBytesLength("asmzoom")==1&&pref.getBytes("asmzoom",&z,1)==1&&z<5)freeZoomSetting=z;
        if(pref.getBytesLength("cal")==sizeof cal)pref.getBytes("cal",&cal,sizeof cal);
        pref.end();
    }
    if (wifiBoot && !MEKWiFiConfig::SSID_BOX[0]) {
        Serial.println("Wi-Fi not configured; disabled for this boot");
        wifiBoot = false;
    }
    bootStage131("WIFI_BEGIN");
    wifiRecovery39=wifiBoot&&!wifiAllowed39(wifiBoot,int(esp_reset_reason()));
    if(wifiRecovery39)Serial.println("[DMA39] Panic recovery: Wi-Fi skipped this boot; preference unchanged");
    dmaReport39("before-wifi");
    const uint32_t wifiStart=micros();
    if(wifiBoot&&!wifiRecovery39){
        WiFi.persistent(false);
        if(SafeSD::lockForNetwork()&&WiFi.mode(WIFI_STA)){
            radio=true;
            SafeSD::networkStarted();
            WiFi.setAutoReconnect(false);
            if(MEKWiFiConfig::SSID_BOX[0])WiFi.begin(MEKWiFiConfig::SSID_BOX,MEKWiFiConfig::MOT_DE_PASSE_BOX);
        }
        else{
            notice(tr("Initialisation Wi-Fi echouee ; SD differee ; relancer sans Wi-Fi","Hosted init failed; SD deferred for safety; reboot Wi-Fi OFF"));
        }
    }
    wifiInitUs=micros()-wifiStart;
    dmaReport39("after-wifi");
    bootStage131("SD_BEGIN");
    if(!wifiBoot||wifiRecovery39||radio){
        const uint32_t sdStart=micros();
        SafeSD::mount();
        sdMountUs=micros()-sdStart;
    }
    dmaReport39("after-sd");
    bootStage131("LCD_BEGIN");
    if(Display::begin()){
        // panel settling interval; keep the backlight dark, no RGB splash.
        delay(1200);
        uint32_t sw=0,hw=0;
        const bool qualified = Display::qualifyPpa(sw,hw);
        ppaBootQualified = qualified;
        ppa = GraphicsPolicy13::selectPpa(qualified, sw, hw, P4_FORCE_QUALIFIED_PPA);
        Serial.printf("[GFX13] profile=%s qualified=%u selected=%u CPU_us=%lu PPA_us=%lu\n",
        Display::doubleBuffered()?"DOUBLE_EXPERIMENTAL":"RC45_COPY", unsigned(qualified), unsigned(ppa),
        (unsigned long)sw, (unsigned long)hw);
        Serial.printf("[GFX91] PPA qualification=%u CPU_us=%lu PPA_us=%lu double=%u\n",unsigned(qualified),(unsigned long)sw,(unsigned long)hw,unsigned(Display::doubleBuffered()));
        gfx::init(Display::canvas());
        Display::setBrightness(100);
        if(Touch::begin()&&!TouchMath::valid(cal))calibrate();
    }
    dmaReport39("after-lcd");
    bootStage131("STUDIO_BEGIN");
    textBuffer=(char*)heap_caps_malloc(128*1024,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    srecData=(uint8_t*)heap_caps_malloc(0x8000-0x900,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    seen=(uint8_t*)heap_caps_malloc((0x8000-0x900+7)/8,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    studioRecord=static_cast<StudioDraft42::Free*>(heap_caps_malloc(sizeof(StudioDraft42::Free),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    if(studioStore.begin()&&studioRecord&&ensureFreeEditor()){
        size_t n=0;
        if(studioStore.load(0,studioRecord,sizeof(*studioRecord),n)&&n==sizeof(*studioRecord)&&StudioDraft42::unpack(*studioRecord,*freeEditor)){
            studioSaved=studioObserved=StudioDraft42::contentChecksum(*studioRecord);
        }
        studioScan();
    }
    workspaceLoad141();
    if(!Display::ready()||!Touch::ready()){
        powerOn=true;
        bootTutor();
    }
    dirty=true;
    Serial.printf("[RES43] reset_reason=%d ffat=%u ppa_requested=%u\n",int(esp_reset_reason()),unsigned(studioStore.mounted),unsigned(ppa));
    bootStage131("READY");
#if defined(ARDUINO_ARCH_ESP32) || MEX_CPU_DUAL_CORE
    const int uiCore=xPortGetCoreID();
#else
    const int uiCore=-1;
#endif
    const bool dual=cpu139.start(cpuWorker139,uiCore);
    Serial.printf("[CORE139] start=%s ui=%d target=%d\n",dual?"OK":"SINGLE_FALLBACK_OR_AB",cpu139.uiCore(),cpu139.targetCore());
    dmaReport39("after-studio-cpu");
    {
        CpuTask139::Guard transaction(cpu139);
        resourceReport("boot");
    }
}
void mexP4Loop() {
    const uint32_t loopStart = micros();
    perf138.beginLoop(loopStart);
    {// All Machine accesses on the UI side form one serialized transaction.
        const uint32_t beforeLock=micros();
        CpuTask139::Guard transaction(cpu139);
        if (cpu139.active()) qualification14.uiWait.add(uint32_t(micros()-beforeLock));
        if((saveStage43==100||saveStage43==101)&&millis()-saveDoneAt43>=1200u){
            saveStage43=0;
            dirty=true;
        }
        if(view==TAPE&&message[0]&&uint32_t(millis()-noticeAt462)>=5000u&&(!k46||!k46->confirmOp)){
            message[0]=0;
            dirty=true;
        }
        if(restartArmed43&&millis()-restartAt43>=8000u){
            restartArmed43=false;
            dirty=true;
        }
        if(cpuStopSeen139!=cpuStopEpoch139) {
            cpuStopSeen139=cpuStopEpoch139;
            dirty=true;
        }
        {
            Perf138::Scope measure(perf138.touch, perfClock138);
            touchTick();
        }
        if (menu) {
            slideSide = menu;
            if (slide < 320) {
                slide = min(320, slide + 48);
                dirty = true;
            }
        }
        else if (slide) {
            slide = max(0, slide - 48);
            dirty = true;
        }
        if (seq.ready(millis())) {
            seq.cancel();
            powerOn = true;
            powerChangedAt = millis();
            setView(HOME);
            powerTrace("ON_REQUEST");
            bootTutor();
            powerTrace("ON_READY");
        }
        // Avoid querying Wi-Fi status on every loop after the server has started.
        if (radio && !webUp && WiFi.status() == WL_CONNECTED) beginWeb();
        if (webUp) {
            const uint32_t t = micros();
            web.handleClient();
            resources.web.add(micros() - t);
        }
        if (port2Active15 && (!powerOn || !ready || view!=TERM || basicSending ||
        uint32_t(millis()-port2At15)>30000u)) port2Close15();
        checkpointTick19();
        port2Pump19();
        if (!TapeAudio9::playing) studioPersistTick();
        workspaceTick141();
        tape46Tick();
        const bool wasAudio = TapeAudio9::playing;
        if (wasAudio) {
            Perf138::Scope measure(perf138.audio, perfClock138);
            TapeAudio9::tick();
            if(TapeAudio9::dataMode46)for(unsigned i=0;i<5&&TapeAudio9::playing;++i)TapeAudio9::tick();
            if (!TapeAudio9::playing) dirty = true;
        }
        if (TapeAudio9::playing && ready && !mex_is_stopped()) {
            TapeAudio9::stop();
            dirty = true;
        }
        if (powerOn && ready) {
            if(cpuFault139) {
                cpuFault139=false;
                if(mex_is_stopped() && mex_fault()[0]) notice(mex_fault());
            }
            const uint32_t t = micros(), dt = t - lastCPU;
            lastCPU = t;
            if (!cpu139.active() && !mex_is_stopped()) {
                const uint32_t cpuStart = micros();
                if (mex_run(mexP4CycleBudget(dt)) < 0) {
                    qualification14.runError();
                    notice(mex_fault());
                }
                resources.cpu.add(micros() - cpuStart);
            }
            int c;
            {
                Perf138::Scope measure(perf138.serialTx, perfClock138);
                while ((c = mex_receive()) >= 0) {
                    terminal.receive(c);
                    basicObserve32(unsigned(c));
                    if (basicActive() && c == 'T' && strstr(terminal.line(terminal.last()), "WHAT")) {
                        basicCancel("WHAT | transfer interrupted");
                        notice(tr("WHAT : verifier syntaxe, LIST et invite BASIC", "WHAT: check syntax, LIST and BASIC prompt"));
                    }
                    Serial.write(uint8_t(c));
                    if (view == HOME || view == TERM) dirty = true;
                }
            }
            // Refresh after potentially blocking work; bootTutor may have reset lastRate.
            const uint32_t now = millis();
            const uint32_t rateElapsed = now - lastRate;
            if (rateElapsed >= 1000u) {
                const uint64_t cycles = mex_cycles();
                rate = (cycles >= cyclesAt) ? (cycles - cyclesAt) * 1000 / rateElapsed : 0;
                cyclesAt = cycles;
                lastRate = now;
                if (view == DIAG) dirty = true;
            }
        }
        // Web/touch may have started a BASIC transfer during this very iteration.
        basicTransferTick(millis());
        basicInterruptTick40(millis());
        if (Serial.available()) {
            Perf138::Scope measure(perf138.serialRx, perfClock138);
            while (Serial.available()) {
                const int c = Serial.read();
                if (!powerOn) {
                    if ((c == 'p' || c == 'P') && !offAt) {
                        powerOn = true;
                        powerChangedAt = millis();
                        powerTrace("ON_SERIAL");
                        bootTutor();
                        setView(HOME);
                    }
                }
                else if (ready) {
                    if (!basicActive()||c==3)clearSerialBasic54();
                    if (c == 3 && !captureReady47 && !transitionPending50) {
                        if(basicActive())interruptBasic40();
                        else{
                            basicCancel("BASIC transfer cancelled");
                            mex_resume();
                            mex_send(0x18);
                        }
                    }
                    else if (basicActive()) {
                        serialBasicInput54(c);
                    }
                    else if (c != 10 && !basicSending && !basicWaitTutor38 && !captureReady47 && !transitionPending50) {
                        forgetRam32();
                        mex_note_program_change52();
                        mex_send(c);
                    }
                }
            }
        }
        if (seq.pending && !Display::ready()) {
            seq.cancel();
            powerOn = true;
            powerChangedAt = millis();
            bootTutor();
        }
        const uint32_t now = millis();
        if (powerOn && ready && lastCpuState != (!mex_is_stopped() ? 2 : 1)) dirty = true;
        const bool liveRefresh = powerOn && (
        (view == DIAG && Perf138::diagDue(now, lastDraw)) ||
        (view == TAPE && (TapeAudio9::playing || tape46Busy() || (k46&&k46->touchKey>=0&&now-k46->touchAt<500u)) && now - lastDraw >= 125u) ||
        ((view == DEBUG || view == MEM) && ready && !mex_is_stopped() &&
        now - lastDraw >= (view == MEM ? 500u : debugRefreshMs)));
        const bool displaySlot = Display::service();
        if (displaySlot && (dirty || seq.pending || (!powerOn && now - lastDraw >= (offAt ? 65u : 250u)) || liveRefresh) && now - lastDraw >= 40u) {
            draw();
            lastDraw = millis();
        }
        const int cpuState = !ready ? 0 : mex_is_stopped() ? 1 : 2;
        if (cpuState != lastCpuState) {
            lastCpuState = cpuState;
            if(cpu139.active()) dirty=true;// CPU may have changed during LCD presentation.
            Serial.printf("\n[CPU43] ms=%lu state=%s view=%s pc=%06lX\n", (unsigned long)millis(), cpuState == 0 ? "NA" : cpuState == 1 ? "STOP" : "RUN", viewId(view), (unsigned long)(ready ? mex_reg(MEX_PC) : 0));
        }
        resources.loop.add(micros() - loopStart);
        const uint32_t end = millis();
        if (end - diagLast >= 15000u) {
            diagLast = end;
            resourceReport("periodic");
        }
        if (resources.loop.last >= 100000u && end - slowLast >= 2000u) {
            slowLast = end;
            Serial.printf("[RES43] slow_loop ms=%lu us=%lu view=%s\n", (unsigned long)end, (unsigned long)resources.loop.last, viewId(view));
        }
    }// release machine mutex before yielding to the CPU task
    delay(1);
}
