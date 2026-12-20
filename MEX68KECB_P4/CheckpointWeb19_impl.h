// staged PC checkpoint file transfer and bounded ACIA2 file sender.
// All calls execute inside the existing machine mutex. No Flash/SD writes.
void webReply(int code,const char* text);

static uint8_t* checkpointBuffer19=nullptr;
static uint32_t checkpointToken19=0, checkpointAt19=0;
static size_t checkpointOffset19=0;
static bool checkpointUpload19=false;
// bind an incoming file to the stopped machine at transfer start.
static uint32_t checkpointGeneration53=0, checkpointPC53=0;
static uint64_t checkpointCycles53=0;
static uint32_t checkpointFingerprint54=0;
// A canonical state CRC detects changes to registers, RAM and supported I/O,
// including edits that leave PC/cycles unchanged. It is not authentication.
static bool checkpointFingerprintFrom54(uint8_t* scratch,size_t n,uint32_t& result){
    if(n<4||!mex_checkpoint_export19(scratch,n))return false;
    result=0;
    for(unsigned i=0;i<4;++i)result|=uint32_t(scratch[n-4+i])<<(8*i);
    return true;
}
static bool checkpointUnchanged54(size_t n){
    uint8_t* scratch=static_cast<uint8_t*>(heap_caps_malloc(n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    if(!scratch)return false;
    uint32_t fingerprint=0;
    const bool ok=checkpointFingerprintFrom54(scratch,n,fingerprint)&&fingerprint==checkpointFingerprint54;
    heap_caps_free(scratch);
    return ok;
}
static constexpr size_t CheckpointChunk19=1024;

void checkpointCancel19() {
    if(checkpointBuffer19)heap_caps_free(checkpointBuffer19);
    checkpointBuffer19=nullptr;
    checkpointOffset19=0;
    checkpointUpload19=false;
}

static bool checkpointGuardWeb19() {
    return powerOn && ready && view==DEBUG && mex_is_stopped() &&
    !mex_fault()[0] && !basicSending && !port2Active15 && !TapeAudio9::playing &&
    !pressed && !menu && !slide && !studioModal && !editActive() && !calibrating;
}

void checkpointTick19() {
    if(checkpointBuffer19 && (!checkpointGuardWeb19() ||
    uint32_t(millis()-checkpointAt19)>60000u ||
    (checkpointUpload19&&(checkpointGeneration53!=mex_image_generation52()||
    checkpointPC53!=mex_reg(MEX_PC)||checkpointCycles53!=mex_cycles()))))checkpointCancel19();
}

static int hexDigit19(char c) {
    if(c>='0'&&c<='9')return c-'0';
    if(c>='a'&&c<='f')return c-'a'+10;
    if(c>='A'&&c<='F')return c-'A'+10;
    return -1;
}

static bool parseHex19(const char* p,size_t n,uint32_t& v) {
    if(!n||n>8)return false;
    v=0;
    for(size_t i=0;i<n;++i){
        int h=hexDigit19(p[i]);
        if(h<0)return false;
        v=(v<<4)|unsigned(h);
    }
    return true;
}

void checkpointAction19(const String& body) {
    checkpointTick19();
    const size_t total=mex_checkpoint_file_size19();
    if(body.length()>2*CheckpointChunk19+64 || strlen(body.c_str())!=body.length() ||
    strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed") || !checkpointGuardWeb19()) {
        webReply(409,"Checkpoint: DEBUG / STOP / explicit confirmation required");
        return;
    }
    const char* c=body.c_str()+13;
    if(basicActive()&&(!strcmp(c,"import")||checkpointUpload19)){
        checkpointCancel19();
        webReply(409,"Save BASIC to tape and return to TUTOR first");
        return;
    }
    if(!strcmp(c,"export")||!strcmp(c,"import")) {
        if(checkpointBuffer19){
            webReply(409,"Checkpoint transfer already active (60s timeout)");
            return;
        }
        checkpointBuffer19=static_cast<uint8_t*>(heap_caps_malloc(total,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
        if(!checkpointBuffer19){
            webReply(503,"PSRAM unavailable");
            return;
        }
        checkpointUpload19=!strcmp(c,"import");
        checkpointGeneration53=mex_image_generation52();
        checkpointPC53=mex_reg(MEX_PC);
        checkpointCycles53=mex_cycles();
        if(!checkpointFingerprintFrom54(checkpointBuffer19,total,checkpointFingerprint54)) {
            checkpointCancel19();
            webReply(409,"Checkpoint export refused: unsupported CPU state");
            return;
        }
        if(++checkpointToken19==0)++checkpointToken19;
        checkpointOffset19=0;
        checkpointAt19=millis();
        char reply[40];
        snprintf(reply,sizeof reply,"%08lX:%u",(unsigned long)checkpointToken19,unsigned(total));
        webReply(200,reply);
        return;
    }
    const char* sep=strchr(c,':');
    if(!checkpointBuffer19||!sep){
        webReply(409,"No active checkpoint transfer");
        return;
    }
    const char* token=sep+1;
    const char* arg=strchr(token,':');
    uint32_t t=0;
    if(!parseHex19(token,arg?size_t(arg-token):strlen(token),t)||t!=checkpointToken19){
        webReply(409,"Stale checkpoint transfer");
        return;
    }
    const size_t op=size_t(sep-c);
    if(op==6&&!strncmp(c,"cancel",6)&&!arg){
        checkpointCancel19();
        webReply(200,"OK");
        return;
    }
    if(op==6&&!strncmp(c,"finish",6)&&!arg&&!checkpointUpload19){
        checkpointCancel19();
        webReply(200,"OK");
        return;
    }
    if(op==6&&!strncmp(c,"commit",6)&&!arg&&checkpointUpload19){
        if(checkpointOffset19==total&&!checkpointUnchanged54(total)){
            checkpointCancel19();
            webReply(409,"Checkpoint cancelled: live CPU/RAM state changed or PSRAM unavailable");
            return;
        }
        const bool ok=checkpointOffset19==total&&mex_checkpoint_import19(checkpointBuffer19,total);
        checkpointCancel19();
        if(!ok){
            webReply(409,"Checkpoint rejected: size / CRC / ROM / CPU state; machine unchanged");
            return;
        }
        forgetRam32();
        entryKnown=false;
        debugCompare=false;
        disFollow=true;
        tracePage=0;
        terminal.reset();
        termOffset=0;
        inputLen=0;
        input[0]=0;
        cyclesAt=mex_cycles();
        lastRate=millis();
        rate=0;
        mem=mex_reg(MEX_PC)&0xfffff0u;
        strcpy(programName,"Checkpoint PC");
        notice(tr("Etat PC restaure a STOP ; source et replay a recharger","PC checkpoint restored at STOP; source/replay invalidated"));
        dirty=true;
        webReply(200,"OK");
        return;
    }
    if(!arg){
        webReply(400,"Checkpoint offset required");
        return;
    }
    ++arg;
    const char* data=strchr(arg,':');
    uint32_t offset=0;
    if(!parseHex19(arg,data?size_t(data-arg):strlen(arg),offset)||offset>=total){
        webReply(400,"Invalid checkpoint offset");
        return;
    }
    // ESP32-P4: size_t and uint32_t can have different underlying types.
    const size_t n = std::min<size_t>(
    CheckpointChunk19, total - static_cast<size_t>(offset));
    if(op==4&&!strncmp(c,"read",4)&&!data&&!checkpointUpload19){
        // A 2 KiB response, not a 90 KiB String on the scarce internal heap.
        char* result=static_cast<char*>(heap_caps_malloc(2*n+1,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
        if(!result){
            webReply(503,"PSRAM unavailable");
            return;
        }
        const char* digits="0123456789abcdef";
        for(size_t i=0;i<n;++i){
            unsigned b=checkpointBuffer19[offset+i];
            result[2*i]=digits[b>>4];
            result[2*i+1]=digits[b&15];
        }
        result[2*n]=0;
        checkpointAt19=millis();
        webReply(200,result);
        heap_caps_free(result);
        return;
    }
    if(op==5&&!strncmp(c,"write",5)&&data&&checkpointUpload19){
        ++data;
        if(offset!=checkpointOffset19||strlen(data)!=2*n){
            webReply(409,"Checkpoint chunk out of sequence / wrong length");
            return;
        }
        for(size_t i=0;i<2*n;++i)if(hexDigit19(data[i])<0){
            webReply(400,"Invalid checkpoint hex");
            return;
        }
        for(size_t i=0;i<n;++i)checkpointBuffer19[offset+i]=uint8_t(hexDigit19(data[2*i])*16+hexDigit19(data[2*i+1]));
        checkpointOffset19+=n;
        checkpointAt19=millis();
        webReply(200,"OK");
        return;
    }
    webReply(400,"Invalid checkpoint operation");
}

// Port 2 file sender: validated S-Record text, no implicit LO2 or direct RAM load.
// Each byte is accepted only when the emulated ACIA RX data register is empty.
static constexpr size_t Port2Max19=8192;

void port2File19(const String& body) {
    const size_t n=body.length()>=13?body.length()-13:0;
    if(strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")||
    view!=TERM||!ready||!port2Active15||basicSending||mex_is_stopped()||
    mex_fault()[0]||port2Queue19||!n||n>Port2Max19||strlen(body.c_str())!=body.length()||
    uint32_t(millis()-port2At15)>30000u){
        webReply(409,"ACIA2: connected, RUN, explicit file (<=8192 bytes), no active transfer required");
        return;
    }
    constexpr size_t cap=0x8000-0x900;
    uint8_t* validation=static_cast<uint8_t*>(heap_caps_malloc(cap+(cap+7)/8,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    if(!validation){
        webReply(503,"PSRAM unavailable");
        return;
    }
    const char* wire=body.c_str()+13;
    SRecordImage image{
    };
    const char* error=nullptr;
    const bool valid=parseSRecord(wire,validation,validation+cap,cap,image,error);
    heap_caps_free(validation);
    if(!valid){
        webReply(400,error?error:"Invalid S-Record");
        return;
    }
    port2Queue19=static_cast<uint8_t*>(heap_caps_malloc(n,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    if(!port2Queue19){
        webReply(503,"PSRAM unavailable");
        return;
    }
    memcpy(port2Queue19,wire,n);
    port2Size19=unsigned(n);
    port2Sent19=0;
    port2At15=port2ProgressAt19=millis();
    port2Result19="sending";
    webReply(200,"OK");
}

void port2Pump19() {
    if(!port2Queue19)return;
    if(!powerOn||!ready||view!=TERM||!port2Active15||basicSending||mex_is_stopped()||mex_fault()[0]){
        port2Cancel19("stopped");
        return;
    }
    if(uint32_t(millis()-port2ProgressAt19)>10000u){
        port2Cancel19("RX timeout");
        return;
    }
    // One byte per iteration. No busy waiting, no retries after cancellation.
    if(mex_host_send(port2Queue19[port2Sent19])){
        ++port2Sent19;
        port2At15=port2ProgressAt19=millis();
        if(port2Sent19==port2Size19)port2Cancel19("sent to ACIA; verify on TUTOR");
    }
}
