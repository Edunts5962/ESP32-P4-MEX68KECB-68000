// shared TFT / Web operations. All serial bytes go to the existing MC68000 ACIA.
#include "BasicFlash30.h"
#include "BasicList32.h"
Basic8::Draft basicDraft;
BasicFlash30::Store basicFlash30;
unsigned basicSavedRevision30 = 0;
bool basicSavedKnown30 = false;
const char* basicStorage30 = "-";
unsigned basicPanel30 = 0;// 1 open, 2 save, 3 examples, 4 new, 5 delete, 6 transfer, 7 start
void saveDialog1322(bool basic);

unsigned example8=0;
char termHistory[8][120]{
};
unsigned termHistoryCount=0, termHistoryPos=0;
bool termAscii=false, termHelp=false;
unsigned termGuide=0;
#include "TutorGuide133.h"
#include "VintageKeys31.h"
unsigned termKeyPage31=0, termCategory31=0;
bool termControls31=false;
const char* category31(unsigned i) {
    const char* fr[]={
        "Tout","Aide","Memoire","Registres","Execution","Ports"
    };
    const char* eng[]={
        "All","Help","Memory","Registers","Execute","Ports"
    };
    return en?eng[i]:fr[i];
}
char termDraft133[sizeof input]{
};

void resetHistoryNav133() {
    termHistoryPos = termHistoryCount;
}
void recall133(const char* line) {
    termUndo43.checkpoint(input);
    snprintf(input, sizeof input, "%s", line);
    inputLen = strlen(input);
    dirty = true;
}
void basicError134(const Basic8::Check& check) {
    char msg[110];
    snprintf(msg,sizeof msg,"BASIC %s %u: %s",tr("ligne","line"),check.row,check.error);
    notice(msg);
}
// The editor keeps a separate PSRAM history for BASIC; every accepted keystroke
// updates the authoritative draft revision immediately (including incomplete lines).
FreeTextEditor* basicEditor34=nullptr;
void resetBasicUi30(){
    basicPanel30=0;
    editorMenu34=editorContext34=false;
    if(basicEditor34)editorClearSelection34(*basicEditor34);
    if(freeEditor)editorClearSelection34(*freeEditor);
}
unsigned basicEditorRevision34=0;
char basicNormalized34[Basic8::Capacity]{
};
FreeTextEditor* syncBasicEditor34(){
    if(!basicEditor34){
        void* mem=heap_caps_malloc(sizeof(FreeTextEditor),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if(!mem)return nullptr;
        basicEditor34=new(mem) FreeTextEditor();
        basicEditor34->limit=Basic8::Capacity-1;
        basicEditor34->allowTab=false;
        basicEditorRevision34=basicDraft.revision+1;
    }
    auto& e=*basicEditor34;
    if(basicEditorRevision34!=basicDraft.revision){
        if(!e.assign(basicDraft.text,basicName32))return nullptr;
        e.history.clear();
        e.keyboard=false;
        basicEditorRevision34=basicDraft.revision;
    }
    snprintf(e.draft.name,sizeof e.draft.name,"%s",basicName32);
    return &e;
}
void basicChanged34(bool ok){
    if(ok&&basicEditor34&&basicDraft.assignEditable(basicEditor34->draft.text)){
        basicEditorRevision34=basicDraft.revision;
        editorReveal34(*basicEditor34);
        notice(tr("Source modifiee","Source modified"));

    }
    else notice(tr("Action impossible / texte trop long","Action unavailable / source too long"));
}
const char* basicCanonical34(bool unique=false){
    Basic8::Check check{
    };
    if(!Basic8::normalize(basicDraft.text,basicNormalized34,&check)||
    (unique&&!Basic8::uniqueLines(basicNormalized34,&check))){
        basicError134(check);
        return nullptr;
    }
    return basicNormalized34;
}
void basicOpened32(const char* name,const char* path) {
    snprintf(basicName32,sizeof basicName32,"%s",name);
    snprintf(basicPath32,sizeof basicPath32,"%s",path?path:"");
    basicSavedKnown30=true;
    basicSavedRevision30=basicDraft.revision;
    basicStorage30=path&&*path?"SD":"-";
}
void basicNewIdentity32(const char* name) {
    snprintf(basicName32,sizeof basicName32,"%s",name);
    basicPath32[0]=0;
    basicSavedKnown30=false;
    basicStorage30="-";
}
bool importBasic8(const char* source){
    Basic8::Check check{
    };
    if(!basicDraft.assign(source,&check)){
        basicError134(check);
        return false;
    }
    basicNewIdentity32("PROGRAM.BAS");
    setView(BASIC);
    notice(tr("Programme ouvert","Program opened"));
    return true;
}
bool basicActive(){
    return ready&&powerOn&&entryKnown&&entryPC==0x900&&!strcmp(programName,"Tiny BASIC 1.2");
}
// A transfer is explicitly confirmed and paced. It is not a ROM-level LOAD command.
// A quiet serial line is not proof of a BASIC prompt; operator must verify it first.
char basicWire[Basic8::Capacity+8]{
};
unsigned basicSent=0, basicTotal=0;
uint32_t basicNextAt=0, basicWaitAt=0;
bool basicSending=false;
bool basicAutoRun38=false, basicWaitTutor38=false;
static bool basicTutorAutoRun53=true;
uint32_t basicTutorDeadline38=0, basicTutorRevision38=0;
bool basicRun32();
// The photographed authentic prompt is a standalone > after the banner / OK.
// This path deliberately refuses other transcripts rather than guessing.
enum class BasicPhase32 {
    Idle, Boot, New, Line, List, Capture47 };
BasicPhase32 basicPhase32=BasicPhase32::Idle;
BasicList32::Listing basicList32;
char basicRxLine32[Basic8::Line+16]{
};
unsigned basicRxLen32=0;
unsigned basicOffset32=0, basicTransferRevision32=0;
uint32_t basicDeadline32=0, basicTotalDeadline32=0;
bool basicPrompt32=false, basicBad32=false;
static unsigned captureBytes47=0,captureLast47=0;
static bool captureTransition47=false,captureReady47=false;
static void cancelTransition50();
static char captureName47[80]{
};
static void captureFinished47();
static void captureLine47(const char* raw){
    while(*raw==' ')++raw;
    if(!*raw||!strcmp(raw,"OK")||!strcmp(raw,"LIST")||!strcmp(raw,">LIST")||!strcmp(raw,"> LIST")||BasicList32::prompt(raw))return;
    const unsigned n=Basic8::number(raw);
    const size_t len=strlen(raw);
    if(!n||n<=captureLast47||len>Basic8::Line||captureBytes47+len+2>Basic8::Capacity){
        basicBad32=true;
        return;
    }
    memcpy(basicWire+captureBytes47,raw,len);
    captureBytes47+=len;
    basicWire[captureBytes47++]='\n';
    basicWire[captureBytes47]=0;
    captureLast47=n;
}
void basicRxReset32(uint32_t now) {
    basicRxLen32=0;
    basicRxLine32[0]=0;
    basicPrompt32=false;
    basicBad32=false;
    basicDeadline32=now+10000u;
}
void basicObserve32(unsigned c) {
    if(!basicSending||basicPhase32==BasicPhase32::Idle)return;
    if(c=='\r'||c=='\n') {
        if(basicRxLen32) {
            if(strstr(basicRxLine32,"WHAT"))basicBad32=true;
            if(basicPhase32==BasicPhase32::Capture47)captureLine47(basicRxLine32);
            if(basicPhase32==BasicPhase32::List&&!BasicList32::prompt(basicRxLine32))
            basicList32.line(basicRxLine32,basicWire);
        }
        basicRxLen32=0;
        basicRxLine32[0]=0;
        return;
    }
    if(c<32||c>126)return;
    if(basicRxLen32+1>=sizeof basicRxLine32){
        basicBad32=true;
        return;
    }
    basicRxLine32[basicRxLen32++]=char(c);
    basicRxLine32[basicRxLen32]=0;
    basicPrompt32=BasicList32::prompt(basicRxLine32);
    // Detect WHAT even before a newline; a conservative false rejection is safe.
    if(strstr(basicRxLine32,"WHAT"))basicBad32=true;
}
bool basicSendPhase32(BasicPhase32 phase,const char* command,uint32_t now) {
    basicPhase32=phase;
    basicRxReset32(now);
    return sendText(command);
}

void basicCancel(const char* reason){
    const bool pending=basicSending||basicWaitTutor38;
    basicAutoRun38=basicWaitTutor38=false;
    const bool capture=basicPhase32==BasicPhase32::Capture47;
    if(capture){
        captureReady47=false;
        captureTransition47=false;
    }
    if(!pending)return;
    basicSending=false;
    basicPhase32=BasicPhase32::Idle;
    forgetRam32();
    if(capture)cancelTransition50();
    notice(reason);
    Serial.printf("[BASIC8] cancelled sent=%u total=%u\n",basicSent,basicTotal);
}
void cancelBasicOnReset(){
    basicCancel("BASIC transfer cancelled by RESET");
}
bool basicTransfer(){
    if(!basicActive()||mex_is_stopped()||mex_pending_input()||!basicDraft.lines()||basicSending){
        notice(tr("BASIC actif, invite et source requis","BASIC running, prompt and source required"));
        return false;
    }
    const char* canonical=basicCanonical34(true);
    if(!canonical||!*canonical)return false;
    strcpy(basicWire,"NEW\r");
    basicTotal=4;
    for(const char* p=canonical;*p;++p)basicWire[basicTotal++]=*p=='\n'?'\r':*p;
    basicWire[basicTotal]=0;
    mex_note_program_change52();
    forgetRam32();
    basicSent=0;
    basicSending=true;
    basicNextAt=basicWaitAt=millis();
    termOffset=0;
    setView(TERM);
    notice(tr("Transfert NEW + source; ne pas saisir de commande","Transferring NEW + source; do not enter commands"));
    Serial.printf("[BASIC8] begin bytes=%u\n",basicTotal);
    return true;
}
bool basicLoad32() {
    if(!powerOn||!ready||basicSending||mex_is_stopped()||mex_pending_input()) {
        notice(tr("Programme ou invite indisponible","Program or prompt unavailable"));
        return false;
    }
    const char* canonical=basicCanonical34(true);
    if(!canonical||!*canonical)return false;
    const bool active=basicActive();
    if(active&&!BasicList32::prompt(terminal.line(terminal.last()))) {
        notice(tr("Attendre l'invite BASIC >","Wait for BASIC > prompt"));
        return false;
    }
    if(!active) {
        startBasic();
        if(!basicActive())return false;
    }
    mex_note_program_change52();
    forgetRam32();
    strcpy(basicWire,canonical);
    basicTransferRevision32=basicDraft.revision;
    basicOffset32=0;
    basicSent=0;
    basicTotal=strlen(basicWire);
    basicTotalDeadline32=millis()+180000u;
    basicSending=true;
    basicPhase32=BasicPhase32::Boot;
    basicRxReset32(millis());
    setView(TERM);
    termOffset=0;
    notice(tr("Chargement en cours","Loading program"));
    if(active&&!basicSendPhase32(BasicPhase32::New,"NEW\r",millis())) {
        basicCancel(tr("Chargement impossible","Load failed"));
        return false;
    }
    return true;
}
void basicUnifiedTick32(uint32_t now) {
    if(!basicActive()||mex_is_stopped()||view!=TERM||basicDraft.revision!=basicTransferRevision32||basicBad32||
    (int32_t(now-basicDeadline32)>=0||int32_t(now-basicTotalDeadline32)>=0)) {
        basicCancel(tr("Chargement incomplet : verifier le terminal","Incomplete load: check terminal"));
        return;
    }
    if(!basicPrompt32||mex_pending_input())return;
    if(basicPhase32==BasicPhase32::Boot) {
        if(!basicSendPhase32(BasicPhase32::New,"NEW\r",now))basicCancel("NEW refused");
    }
    else if(basicPhase32==BasicPhase32::New||basicPhase32==BasicPhase32::Line) {
        if(basicWire[basicOffset32]) {
            char line[Basic8::Line+2];
            unsigned n=0;
            while(basicWire[basicOffset32]&&basicWire[basicOffset32]!='\n'&&n<Basic8::Line)
            line[n++]=basicWire[basicOffset32++];
            if(basicWire[basicOffset32++]!='\n'){
                basicCancel("Invalid BASIC line");
                return;
            }
            line[n++]='\r';
            line[n]=0;
            basicSent=basicOffset32;
            if(!basicSendPhase32(BasicPhase32::Line,line,now))basicCancel("BASIC line refused");
        }
        else {
            basicList32.begin(basicWire);
            if(!basicSendPhase32(BasicPhase32::List,"LIST\r",now))basicCancel("LIST refused");
        }
    }
    else if(basicPhase32==BasicPhase32::List) {
        if(!basicList32.verified()) {
            basicCancel(tr("LIST different : chargement non confirme","LIST differs: load unconfirmed"));
            return;
        }
        basicSending=false;
        basicPhase32=BasicPhase32::Idle;
        basicLoadedKnown32=true;
        basicLoadedRevision32=basicTransferRevision32;
        snprintf(basicLoadedName32,sizeof basicLoadedName32,"%s",basicName32);
        ramUncertain32=false;
        notice(tr("Programme verifie en RAM","Program verified in RAM"));
        const bool launch=basicAutoRun38;
        basicAutoRun38=false;
        if(launch){
            if(!basicRun32())setView(BASIC);
        }
        else setView(BASIC);
    }
}
bool basicRun32() {
    if(!basicActive()||mex_is_stopped()||basicSending||mex_pending_input()||!basicLoadedKnown32||
    basicLoadedRevision32!=basicDraft.revision||!BasicList32::prompt(terminal.line(terminal.last()))) {
        notice(tr("Charger et verifier le programme d'abord","Load and verify the program first"));
        return false;
    }
    // The verified RUN operation is distinct from arbitrary terminal input.
    const char* command="RUN\r";
    for(;*command;++command)if(!mex_send(uint8_t(*command))){
        forgetRam32();
        return false;
    }
    setView(TERM);
    termOffset=0;
    keyboard=false;
    termHelp=false;
    notice(tr("Programme BASIC lance","BASIC program started"));
    return true;
}
bool basicExecute38(bool resetAllowed, bool autoRun=true) {
    if(!powerOn||!ready||basicSending||basicWaitTutor38){
        notice(tr("Carte indisponible ou transfert actif","Board unavailable or transfer active"));
        return false;
    }
    const char* canonical=basicCanonical34(true);
    if(!canonical||!*canonical)return false;
    if(basicActive()&&!mex_is_stopped()&&BasicList32::prompt(terminal.line(terminal.last()))&&!mex_pending_input()){
        if(autoRun&&basicLoadedKnown32&&basicLoadedRevision32==basicDraft.revision)return basicRun32();
        basicAutoRun38=autoRun;
        if(basicLoad32())return true;
        basicAutoRun38=false;
        return false;
    }
    if(!basicActive()&&!entryKnown&&!strcmp(programName,"TUTOR 1.3")&&!mex_is_stopped()&&!mex_pending_input()&&strstr(terminal.line(terminal.last()),"TUTOR  1.3 >")){
        basicAutoRun38=autoRun;
        if(basicLoad32())return true;
        basicAutoRun38=false;
        return false;
    }
    if(!resetAllowed){
        notice(tr("Confirmer le retour a TUTOR","Confirm return to TUTOR"));
        return false;
    }
    if(protectBasic49())return false;
    // Reset is explicitly authorized; wait for the real prompt, not a delay alone.
    static uint8_t preflight[2966];
    if(!readBasicRom38(preflight))return false;
    resetTutor();
    setView(TERM);
    basicTutorAutoRun53=autoRun;
    basicWaitTutor38=true;
    basicTutorRevision38=basicDraft.revision;
    basicTutorDeadline38=millis()+10000u;
    notice(tr("Demarrage de TUTOR puis BASIC...","Starting TUTOR then BASIC..."));
    return true;
}
void basicTransferTick(uint32_t now){
    if(basicWaitTutor38){
        if(!powerOn||!ready||view!=TERM||basicDraft.revision!=basicTutorRevision38||mex_is_stopped()||int32_t(now-basicTutorDeadline38)>=0){
            basicCancel(tr("TUTOR indisponible : verifier le terminal","TUTOR unavailable: check terminal"));
            return;
        }
        if(strstr(terminal.line(terminal.last()),"TUTOR  1.3 >")&&!mex_pending_input()){
            basicWaitTutor38=false;
            basicAutoRun38=basicTutorAutoRun53;
            if(!basicLoad32())basicAutoRun38=false;
        }
        return;
    }
    if(!basicSending)return;
    if(basicPhase32==BasicPhase32::Capture47){
        if(!basicActive()||mex_is_stopped()||view!=TERM||basicBad32||int32_t(now-basicDeadline32)>=0){
            basicCancel(tr("LIST incomplet : programme conserve","Incomplete LIST: program retained"));
            return;
        }
        if(basicPrompt32&&!mex_pending_input()){
            basicSending=false;
            basicPhase32=BasicPhase32::Idle;
            Basic8::Check check{
            };
            if(!Basic8::normalize(basicWire,basicNormalized34,&check)||!Basic8::uniqueLines(basicNormalized34,&check)){
                cancelTransition50();
                notice(tr("LIST invalide : programme conserve","Invalid LIST: program retained"));
                return;
            }
            captureFinished47();
        }
        return;
    }
    if(basicPhase32!=BasicPhase32::Idle){
        basicUnifiedTick32(now);
        return;
    }
    if(!basicActive()||mex_is_stopped()||view!=TERM){
        basicCancel("BASIC transfer interrupted | LIST before RUN");
        return;
    }
    if(mex_pending_input()){
        if(now-basicWaitAt>=10000u)basicCancel("BASIC RX timeout | LIST before RUN");
        return;
    }
    if(int32_t(now-basicNextAt)<0)return;
    if(basicSent==basicTotal){
        basicSending=false;
        notice(tr("Chargement a verifier (LIST)","Load requires verification (LIST)"));
        Serial.printf("[BASIC8] RX drained bytes=%u (not ROM validation)\n",basicSent);
        return;
    }
    char line[Basic8::Line+2];
    unsigned n=0;
    while(basicSent+n<basicTotal&&n<sizeof(line)-1){
        char c=basicWire[basicSent+n];
        line[n++]=c;
        if(c=='\r')break;
    }
    line[n]=0;
    if(!sendText(line)){
        basicCancel("BASIC RX refused");
        return;
    }
    basicSent+=n;
    basicNextAt=now+200u;
    basicWaitAt=now;
    dirty=true;
}
bool basicSave(){
    notice(tr("Sauver sur la carte SD", "Save to SD card"));
    return false;
}
bool basicLoadLegacy30(){
    char buf[Basic8::Capacity];
    size_t n=0;
    if(!studioStore.load(9,buf,sizeof buf,n)||!BasicFlash30::valid(buf,n)||!basicDraft.assign(buf)) {
        notice(tr("Ancienne Flash FFat vide / invalide", "Legacy FFat empty / invalid"));
        return false;
    }
    basicNewIdentity32("PROGRAM.BAS");
    basicSavedRevision30=basicDraft.revision;
    basicSavedKnown30=true;
    basicStorage30="FFat";
    notice(tr("Ancienne Flash FFat ouverte; RAM CPU intacte", "Legacy FFat opened; CPU RAM unchanged"));
    return true;
}
bool basicLoad(){
    char buf[Basic8::Capacity];
    size_t n=0;
    const auto status=basicFlash30.load(buf,n);
    if(status==BasicFlash30::Result::Missing) return basicLoadLegacy30();
    if(status!=BasicFlash30::Result::Ok || !basicDraft.assign(buf)) {
        notice(tr("NVS illisible; choisir ancienne Flash ou SD", "NVS unreadable; choose legacy Flash or SD"));
        return false;
    }
    basicNewIdentity32("PROGRAM.BAS");
    basicSavedRevision30=basicDraft.revision;
    basicSavedKnown30=true;
    basicStorage30="NVS";
    notice(tr("Programme ouvert", "Program opened"));
    return true;
}
static bool basicDirty55(){
    return basicDraft.text[0]&&(!basicSavedKnown30||basicSavedRevision30!=basicDraft.revision);
}
void basicNew(){
    basicNewIdentity32("PROGRAM.BAS");
    basicDraft.assign("");
    notice(tr("Nouveau brouillon; RAM CPU intacte", "New draft; CPU RAM unchanged"));
}
bool basicExample(){
    char name[80];
    snprintf(name,sizeof name,"EXEMPLE%02u.BAS",example8+1);
    char path[FileBrowser7::PathSize];
    size_t size=0;
    if(!FileBrowser7::join("/MEX68K/examples/basic",name,path,sizeof path)||!textBuffer||!SafeSD::readText(path,textBuffer,Basic8::Capacity,size)||!basicDraft.assign(textBuffer)){
        notice(tr("Exemple BASIC SD absent ou invalide","SD BASIC example missing or invalid"));
        return false;
    }
    basicNewIdentity32(name);
    example8=(example8+1)%Basic8::ExampleCount;
    notice(tr("Exemple charge; RAM CPU intacte", "Example loaded; CPU RAM unchanged"));
    return true;
}
static void basicReplace55(DraftAction55 action,unsigned example=0){
    draftAction55=action;
    draftExample55=example;
    if(basicDirty55()){
        basicPanel30=11;
        dirty=true;
    }
    else{
        basicPanel30=0;
        finishDraft55();
    }
}
void history8(const char* s){
    if(!*s)return;
    if(termHistoryCount==8){
        memmove(termHistory,termHistory+1,7*sizeof termHistory[0]);
        --termHistoryCount;
    }
    snprintf(termHistory[termHistoryCount++],120,"%s",s);
    termHistoryPos=termHistoryCount;
}
void previous8() {
    if (!termHistoryCount || termAscii || basicSending || !termHistoryPos) return;
    if (termHistoryPos == termHistoryCount) snprintf(termDraft133, sizeof termDraft133, "%s", input);
    recall133(termHistory[--termHistoryPos]);
}
void next133() {
    if (termAscii || basicSending || termHistoryPos >= termHistoryCount) return;
    ++termHistoryPos;
    recall133(termHistoryPos == termHistoryCount ? termDraft133 : termHistory[termHistoryPos]);
}
static bool isNewCommand51(const char* line){
    if(!line)return false;
    while(*line==' '||*line=='\t')++line;
    const char* keyword="NEW";
    for(;*keyword;++keyword,++line){
        char c=*line;
        if(c>='a'&&c<='z')c=char(c-'a'+'A');
        if(c!=*keyword)return false;
    }
    while(*line==' '||*line=='\t')++line;
    return *line==0;
}
// Do not forward NEW with a suffix: the historical parser may accept prefixes.
// This is a conservative command filter, not a proof of all BASIC dialect semantics.
static bool newPrefix54(const char* line){
    if(!line)return false;
    while(*line==' '||*line=='\t')++line;
    for(const char* k="NEW";*k;++k,++line){
        char c=*line;
        if(c>='a'&&c<='z')c=char(c-'a'+'A');
        if(c!=*k)return false;
    }
    return true;
}
static bool userTerminalBusy54(){
    return basicSending||basicWaitTutor38||captureReady47||transitionPending50;
}
static char serialLine54[120]{
};
static unsigned serialLen54=0;
static bool serialInvalid54=false;
static void clearSerialBasic54(){
    serialLen54=0;
    serialLine54[0]=0;
    serialInvalid54=false;
}
void terminalEnter8(){
    if(userTerminalBusy54()){
        notice(tr("Transfert ou confirmation en cours","Transfer or confirmation pending"));
        return;
    }
    if(basicActive()&&(serialLen54||serialInvalid54)){
        notice(tr("Ligne USB en cours : terminer ou annuler","USB line pending: finish or cancel"));
        return;
    }
    if(basicActive()&&isNewCommand51(input)){
        requestTransition50(Transition50::BasicNew);
        return;
    }
    if(basicActive()&&newPrefix54(input)){
        notice(tr("Commande NEW ambigue : saisir NEW seul","Ambiguous NEW: enter NEW alone"));
        return;
    }
    char wire[sizeof input+1];
    snprintf(wire,sizeof wire,"%s\r",input);
    if(sendText(wire)){
        history8(input);
        resetHistoryNav133();
        inputLen=0;
        input[0]=0;
        termUndo43.clear();
        termOffset=0;
    }
}
// USB serial BASIC input is line-buffered independently of the TFT draft.
// Reject invalid / overlong lines as a whole; never transmit a truncated NEW.
static void serialBasicInput54(int c){
    if(userTerminalBusy54()||view!=TERM){
        clearSerialBasic54();
        return;
    }
    if(c=='\n')return;
    if(c=='\r'){
        if(serialInvalid54||inputLen){
            clearSerialBasic54();
            notice(tr("Ligne USB refusee / saisie TFT active","USB line refused / TFT input active"));
            return;
        }
        if(isNewCommand51(serialLine54)){
            clearSerialBasic54();
            requestTransition50(Transition50::BasicNew);
            return;
        }
        if(newPrefix54(serialLine54)){
            clearSerialBasic54();
            notice(tr("Saisir NEW seul","Enter NEW alone"));
            return;
        }
        char wire[sizeof serialLine54+1];
        snprintf(wire,sizeof wire,"%s\r",serialLine54);
        if(sendText(wire))history8(serialLine54);
        clearSerialBasic54();
        return;
    }
    if(c==8||c==127){
        if(!serialInvalid54&&serialLen54)serialLine54[--serialLen54]=0;
        return;
    }
    if(c<32||c>126||serialLen54+1>=sizeof serialLine54){
        serialInvalid54=true;
        return;
    }
    if(!serialInvalid54){
        serialLine54[serialLen54++]=char(c);
        serialLine54[serialLen54]=0;
    }
}
void termKey8(char c){
    if(userTerminalBusy54()){
        notice(tr("Transfert ou confirmation en cours","Transfer or confirmation pending"));
        return;
    }
    if(basicActive())termAscii=false;
    if(termAscii){
        char b[2]={
            c,0
        };
        sendText(b);
    }
    else {
        resetHistoryNav133();
        termUndo43.checkpoint(input);
        append(c);
    }
}
bool termControl31(unsigned index){
    if(!termAscii||basicActive()||userTerminalBusy54()||index>=Vintage31::ControlCount)return false;
    char wire[2]={
        char(Vintage31::Controls[index].code),0
    };
    return sendText(wire);
}
void toggleTermMode31(){
    if(basicActive()){
        termAscii=false;
        termControls31=false;
        notice(tr("BASIC : saisie ligne protegee","BASIC: protected line input"));
        return;
    }
    termUndo43.clear();
    termAscii=!termAscii;
    termControls31=false;
    resetHistoryNav133();
}
void termReset18() {
    if(basicActive()||protectedObject52()){
        termResetPending18=false;
        requestReset49();
        return;
    }
    const uint32_t now=millis();
    if(termResetPending18&&now-termResetAt18<5000u){
        termResetPending18=false;
        resetTutor();
    }
    else{
        termResetPending18=true;
        termResetAt18=now;
        notice(tr("Retoucher RESET sous 5 s : RAM perdue","Tap RESET within 5 s: RAM lost"));
    }
}
unsigned termScrollMax18() {
    const unsigned rows=keyboard?5u:12u;
    return terminal.top(rows,terminal.last())-terminal.first();
}
bool basicInterruptPending40=false;
uint32_t basicInterruptAt40=0,basicInterruptLine40=0;
void basicInterruptTick40(uint32_t now){
    if(!basicInterruptPending40)return;
    if(!basicActive()){
        basicInterruptPending40=false;
        return;
    }
    const uint32_t last=terminal.last();
    if(last>basicInterruptLine40&&BasicList32::prompt(terminal.line(last))&&!mex_pending_input()){
        const char* previous=terminal.line(last-1);
        while(*previous==' ')++previous;
        if(!strcmp(previous,"OK")){
            basicInterruptPending40=false;
            if(view==TERM)notice(tr("Invite BASIC recue","BASIC prompt received"));
            return;
        }
    }
    if(uint32_t(now-basicInterruptAt40)>=5000u){
        basicInterruptPending40=false;
        if(view==TERM)notice(tr("Pas de reponse : Pause CPU ou Retour TUTOR","No reply: Pause CPU or Return TUTOR"));
    }
}
bool interruptBasic40(){
    if(!basicActive())return false;
    if(basicSending||basicWaitTutor38){
        basicCancel(tr("Transfert annule - retour TUTOR conseille","Transfer cancelled - return to TUTOR advised"));
        mex_pause();
        return true;
    }
    if(mex_is_stopped()){
        notice(tr("CPU en pause - reprendre avant interruption","CPU paused - resume before interrupt"));
        return false;
    }
    if(basicInterruptPending40){
        notice(tr("Interruption deja transmise","Interrupt already sent"));
        return true;
    }
    if(!mex_send(3)){
        notice(tr("Interruption non transmise","Interrupt not sent"));
        return false;
    }
    basicInterruptPending40=true;
    basicInterruptAt40=millis();
    basicInterruptLine40=terminal.last();
    notice(tr("Ctrl-C transmis - attendre invite BASIC","Ctrl-C sent - wait for BASIC prompt"));
    return true;
}
// Shared paint/hit map for essential terminal commands.
static constexpr EditorLayout34::KeyRect60 termActions60[]={
    {
        20,112
    },{
        138,112
    },{
        256,92
    },{
        354,94
    },{
        454,94
    },{
        554,226
    }
};
void drawTerm8(){
    if(basicActive()){
        iconButton40(20,54,246,42,tr("Editeur","Editor"),Icons40::Code,blue);
        iconButton40(277,54,246,42,tr("Interrompre","Interrupt"),Icons40::Stop,red);
        iconButton40(534,54,246,42,keyboard?tr("Masquer clavier","Hide keyboard"):tr("Clavier","Keyboard"),Icons40::Terminal,blue);
    }
    else{
        button(20,54,144,42,"RESET TUTOR",red);
        button(172,54,144,42,ready&&!mex_is_stopped()?tr("Pause CPU","Pause CPU"):tr("Reprendre","Resume"),ready&&!mex_is_stopped()?red:green);
        button(324,54,144,42,termAscii?"ASCII direct":tr("Saisie ligne","Line input"));
        button(476,54,144,42,keyboard?tr("Masquer","Hide"):tr("Clavier","Keyboard"),keyboard?green:blue);
        button(628,54,144,42,termHelp?tr("Fermer aide","Close help"):tr("Aide","Help"));
    }
    // The header already identifies the loaded image and CPU state.
    if(!basicActive())button(615,99,165,29,"ABORT",red);
    if(termHelp&&basicActive()){
        title(20,143,tr("Aide Tiny BASIC 1.2","Tiny BASIC 1.2 help"),mint);
        const char* lines[]={
            tr("LIST : afficher le programme en memoire.","LIST: show program in memory."),tr("RUN : executer le programme.","RUN: run program."),tr("PRINT : afficher un resultat.","PRINT: display a result."),tr("Retour editeur : modifier ou choisir un programme.","Return to editor: edit or choose a program."),tr("Interrompre : Ctrl-C ; STOP : pause processeur.","Interrupt: Ctrl-C; STOP: pause processor.")
        };
        for(unsigned i=0;i<5;i++)TypeUI::bounded(20,190+i*43,760,lines[i],white,POLICE_20);
        return;
    }
    if(termHelp){
        for(unsigned i=0;i<6;++i)button(20+i*127,130,122,42,category31(i),termCategory31==i?green:blue);
        const auto& card=Tutor133::cards[termGuide];
        char label[120];
        snprintf(label,sizeof label,"%u/%u  %s",termGuide+1,Tutor133::Count,card.command);
        TypeUI::bounded(20,182,760,label,mint,POLICE_30);
        TypeUI::bounded(20,221,760,en?card.en:card.fr,white,POLICE_20);
        TypeUI::bounded(20,250,760,card.syntax,white,POLICE_20);
        TypeUI::bounded(20,280,760,en?card.expectedEn:card.expectedFr,mint,POLICE_20);
        TypeUI::bounded(20,310,760,card.caution,amber,POLICE_18);
        button(20,354,130,45,"<");
        button(160,354,480,45,tr("Copier dans la saisie","Copy to input"),!basicActive()&&!basicSending&&!termAscii?blue:panel);
        button(650,354,130,45,">");
        TypeUI::bounded(20,410,760,tr("Copie seule. Verifier invite et R0 avant ENTER.","Copy only. Check prompt and R0 before ENTER."),amber,POLICE_18);
        return;
    }
    drawTerminal(20,130,650,keyboard?109:258);
    button(677,130,103,30,"^",termOffset>=int(termScrollMax18())?panel:blue);
    button(677,165,103,30,"v",termOffset==0?panel:blue);
    button(677,200,103,30,tr("Fin","End"));
    if(!keyboard)button(677,235,103,30,tr("Debut","Start"));
    int y=keyboard?241:391;
    rect(20,y,484,32,black);
    TypeUI::bounded(25,y+4,474,termAscii?tr("Reception ASCII directe","ASCII RX direct"):input,mint,POLICE_18);
    button(510,y,75,32,"HIST -");
    button(590,y,75,32,"HIST +");
    button(669,y,111,32,"ENTER",green);
    if(keyboard){
        if(termAscii&&termControls31){
            for(unsigned i=0;i<Vintage31::ControlCount;++i)button(20+i*152,282,144,54,Vintage31::Controls[i].label);
            TypeUI::bounded(20,347,760,tr("Ctrl-D : ligne | Ctrl-W : pause de sortie", "Ctrl-D: line | Ctrl-W: pause output"),mint,POLICE_20);
            TypeUI::bounded(20,376,760,tr("Ctrl-X annule la ligne; toute touche reprend la sortie.", "Ctrl-X cancels line; any key resumes output."),amber,POLICE_18);
            button(20,409,760,36,tr("Retour aux caracteres ASCII","Back to ASCII characters"));
            return;
        }
        for(unsigned i=0;i<Vintage31::Cells;++i){
            char k[2]={
                Vintage31::key(basicActive(),termKeyPage31,i),0
            };
            if(k[0])button(20+(i%10)*76,277+(i/10)*32,72,30,k);
        }
        const char* actions[]={
            tr("Espace","Space"),tr("Effacer","Delete"),Vintage31::nextLabel(termKeyPage31),termAscii?"CTRL":tr("Annuler","Undo"),termAscii?"":tr("Retablir","Redo"),"ENTER"
        };
        for(int i=0;i<6;++i)if(*actions[i]){
            const bool inactive=(i==3&&!termAscii&&!termUndo43.canUndo())||(i==4&&!termUndo43.canRedo())||(i==5&&basicSending);
            studioBtn(termActions60[i].x,405,termActions60[i].w,44,actions[i],inactive?panel:i==5?green:blue);
        }
    }
}
void tapTerm8(int x,int y){
    if(basicActive()&&y>=54&&y<96){
        if(x>=20&&x<266){
            if(!basicSending&&!basicWaitTutor38)setView(BASIC);
            else notice(tr("Interrompre le transfert avant de quitter","Interrupt transfer before leaving"));
        }
        else if(x>=277&&x<523)interruptBasic40();
        else if(x>=534&&x<780){
            keyboard=!keyboard;
            termHelp=false;
        }
        return;
    }
    if(y>=54&&y<96){
        if(x>=168)termResetPending18=false;
        if(x<168){
            if(basicActive()&&!basicSending)setView(BASIC);
            else termReset18();
        }
        else if(x<320)cpuToggle();
        else if(x<472){
            toggleTermMode31();
        }
        else if(x<624){
            keyboard=!keyboard;
            termHelp=false;
        }
        else termHelp=!termHelp;
        return;
    }
    termResetPending18=false;
    if(!basicActive()&&y>=99&&y<128&&x>=615){
        abortBoard43();
        return;
    }
    if(termHelp&&basicActive())return;
    if(termHelp){
        if(y>=130&&y<172&&x>=20&&x<782&&(x-20)%127<122){
            const unsigned cat=(x-20)/127;
            if(cat<6){
                termCategory31=cat;
                termGuide=Tutor133::first(cat);
            }
        }
        else if(y>=354&&y<399){
            if(x>=20&&x<150)termGuide=Tutor133::advance(termGuide,termCategory31,false);
            else if(x>=650&&x<780)termGuide=Tutor133::advance(termGuide,termCategory31,true);
            else if(x>=160&&x<640&&!basicActive()&&!basicSending&&!termAscii){
                // Copy only. The operator must explicitly press ENTER.
                resetHistoryNav133();
                recall133(Tutor133::cards[termGuide].command);
                termHelp=false;
            }
        }
        return;
    }
    if(x>=677&&x<780&&y>=130&&y<235){
        if(y<160)termScroll18(5);
        else if(y>=165&&y<195)termScroll18(-5);
        else if(y>=200&&y<230)termOffset=0;
        return;
    }
    if(!keyboard&&x>=677&&x<780&&y>=235&&y<265){
        termOffset=int(termScrollMax18());
        return;
    }
    int row=keyboard?241:391;
    if(y>=row&&y<row+32){
        if(x>=669){
            if(!basicSending){
                if(termAscii&&!basicActive())sendText("\r");
                else terminalEnter8();
            }
        }
        else if(x>=590&&!termAscii)next133();
        else if(x>=510&&!termAscii)previous8();
        else if(x<510&&!keyboard&&!basicSending){
            keyboard=true;
            termHelp=false;
        }
        return;
    }
    if(!keyboard)return;
    if(termAscii&&termControls31){
        if(y>=282&&y<336&&x>=20&&x<780&&(x-20)%152<144){
            termControl31(unsigned((x-20)/152));
        }
        else if(y>=409&&y<445&&x>=20&&x<780)termControls31=false;
        return;
    }
    const int i=Vintage31::hit(x,y,277,32,30);
    if(i>=0){
        const char c=Vintage31::key(basicActive(),termKeyPage31,unsigned(i));
        if(c)termKey8(c);
    }
    else if(y>=405&&y<449){
        const int action=EditorLayout34::hit60(termActions60,6,x);
        if(action==0)termKey8(' ');
        else if(action==1)termKey8(8);
        else if(action==2)termKeyPage31=(termKeyPage31+1)%Vintage31::Pages;
        else if(action==5&&!basicSending){
            if(termAscii&&!basicActive())sendText("\r");
            else terminalEnter8();
        }
        else if(!basicSending&&(action==3||action==4)){
            if(termAscii){
                if(action==3)termControls31=true;
            }
            else{
                if(action==3)termUndo43.undo(input);
                else termUndo43.redo(input);
                inputLen=strlen(input);
                resetHistoryNav133();
            }
        }
    }
}
// explicit file/transfer dialogs; source remains separate from CPU RAM.
void basicCheck30() {
    if(!basicCanonical34(true))return;
    notice(tr("Lignes valides; syntaxe a verifier dans la ROM", "Valid lines; check syntax in ROM"));
}
const char* basicState30(){
    return basicSavedKnown30&&basicSavedRevision30==basicDraft.revision?tr("Enregistre","Saved"):tr("Modifie","Modified");
}
void drawBasic8(){
    if(basicPanel30){
        const char* heading=basicPanel30==11?tr("Brouillon BASIC modifie","Modified BASIC draft"):basicPanel30==8?tr("Autres actions","Other actions"):basicPanel30==10?tr("Revenir a TUTOR et executer ?","Return to TUTOR and run?"):basicPanel30==9?tr("Charger le programme en RAM ?","Load program into RAM?"):basicPanel30==1?tr("Ouvrir un programme", "Open program"):basicPanel30==2?tr("Sauvegarder le brouillon", "Save draft"):basicPanel30==3?tr("Choisir un exemple", "Choose example"):basicPanel30==4?tr("Nouveau programme ?", "New program?"):basicPanel30==5?tr("Supprimer la ligne ?", "Delete line?"):basicPanel30==6?tr("Transfert vers Tiny BASIC", "Transfer to Tiny BASIC"):tr("Demarrer Tiny BASIC 1.2", "Start Tiny BASIC 1.2");
        TypeUI::label(20,55,760,45,heading,mint,POLICE_30);
        if(basicPanel30==11){
            TypeUI::bounded(35,135,730,tr("Le brouillon sera remplace; RAM CPU inchangee.","The draft will be replaced; CPU RAM unchanged."),amber,POLICE_20);
            button(90,188,620,64,tr("Sauver sur SD et continuer","Save to SD and continue"),green);
            button(90,270,620,64,tr("Continuer sans sauvegarder","Continue without saving"),red);
        }
        else if(basicPanel30==1){
            button(60,112,680,52,tr("Derniere sauvegarde interne", "Last internal save"));
            button(60,176,680,52,tr("Carte SD - choisir un fichier BAS", "SD card - choose BAS file"));
            button(60,240,680,52,tr("Ancienne sauvegarde interne", "Legacy internal save"));
            TypeUI::bounded(60,310,680,tr("Ouvrir remplace le brouillon, jamais la RAM CPU.", "Open replaces draft, never CPU RAM."),amber,POLICE_20);
        }
        else if(basicPanel30==2){
            button(60,112,680,60,tr("Flash interne", "Internal storage"),green);
            button(60,188,680,60,tr("Carte SD", "SD card"));
            TypeUI::bounded(60,265,680,tr("Choisir la destination", "Choose destination"),white,POLICE_20);
        }
        else if(basicPanel30==8){
            button(60,112,330,52,tr("Terminal","Terminal"));
            button(410,112,330,52,tr("Demarrer BASIC","Start BASIC"));
            button(60,176,330,52,tr("Transfert manuel","Manual transfer"));
            button(410,176,330,52,tr("Charger RAM","Load RAM"));
            button(60,240,330,52,tr("Supprimer ligne","Delete line"));
            button(410,240,330,52,ready&&!mex_is_stopped()?"STOP CPU":"RUN CPU");
            button(60,304,680,52,tr("Ajouter ligne numerotee","Add numbered line"));
        }
        else if(basicPanel30==9||basicPanel30==10){
            TypeUI::bounded(35,135,730,basicPanel30==10?tr("Le programme actif sera interrompu; retour a TUTOR.","The active program will be stopped; return to TUTOR."):tr("Remplacer le programme BASIC en RAM ?","Replace the BASIC program in RAM?"),amber,POLICE_22);
            button(90,240,620,64,basicPanel30==10?tr("Continuer et executer","Continue and run"):tr("Charger","Load"),green);
        }
        else if(basicPanel30==3){
            for(unsigned i=0;i<Basic8::ExampleCount;++i)button(24+(i%2)*380,108+(i/2)*82,372,70,Basic8::examples[i].name);
            TypeUI::bounded(24,365,752,tr("Un exemple remplace le brouillon; RAM CPU intacte.", "Example replaces draft; CPU RAM unchanged."),amber,POLICE_18);
        }
        else{
            const char* detail=basicPanel30==4?tr("Efface le brouillon actuel, pas la RAM CPU.", "Clears current draft, not CPU RAM."):basicPanel30==5?tr("La ligne sera retiree du brouillon uniquement.", "Removes the line from draft only."):basicPanel30==6?tr("Verifier l'invite BASIC. NEW efface le programme RAM.", "Verify BASIC prompt. NEW clears RAM program."):tr("Charge la ROM BASIC historique verifiee en RAM.", "Loads the verified historical BASIC ROM into RAM.");
            TypeUI::bounded(35,135,730,detail,amber,POLICE_20);
            if(basicPanel30==6)TypeUI::bounded(35,176,730,tr("Apres RX : LIST puis RUN au terminal. Pas de RUN auto.", "After RX: LIST then RUN in terminal. No auto RUN."),white,POLICE_20);
            button(90,240,620,64,tr("Confirmer", "Confirm"),green);
        }
        button(260,402,280,42,tr("Annuler","Cancel"),red);
        return;
    }
    if(auto* e=syncBasicEditor34())drawUnified34(*e,true,0,0);
    else TypeUI::bounded(20,130,760,tr("Memoire editeur indisponible","Editor memory unavailable"),amber,POLICE_20);
}
void tapBasic8(int x,int y){
    if(basicPanel30){
        const unsigned p=basicPanel30;
        if(y>=402&&y<444&&x>=260&&x<540){
            basicPanel30=0;
            cancelDraft55();
            return;
        }
        if(p==11){
            if(x>=90&&x<710&&y>=188&&y<252){
                basicPanel30=0;
                saveDialog1322(true);
            }
            else if(x>=90&&x<710&&y>=270&&y<334){
                basicPanel30=0;
                finishDraft55();
            }
            return;
        }
        if(p==8&&x>=60&&x<740){
            basicPanel30=0;
            if(y>=112&&y<164){
                if(x<390)setView(TERM);
                else if(x>=410)basicPanel30=7;
            }
            else if(y>=176&&y<228){
                if(x<390)basicPanel30=6;
                else if(x>=410)basicPanel30=9;
            }
            else if(y>=240&&y<292){
                if(x<390)basicPanel30=5;
                else if(x>=410)cpuToggle();
            }
            else if(y>=304&&y<356){
                // Optional numbered-line insertion at EOF; normal Enter is plain text.
                if(auto* e=syncBasicEditor34()){
                    unsigned number=0;
                    for(const char* p=e->draft.text;*p;){
                        number=max(number,Basic8::number(p));
                        const char* z=strchr(p,'\n');
                        if(!z)break;
                        p=z+1;
                    }
                    if(number>32757u){
                        notice(tr("Numero maximum atteint","Maximum line number reached"));
                        return;
                    }
                    char line[20];
                    const size_t n=e->length();
                    snprintf(line,sizeof line,"%s%u ",n&&e->draft.text[n-1]!='\n'?"\n":"",number+10u);
                    e->move(n);
                    editorClearSelection34(*e);
                    e->keyboard=true;
                    basicChanged34(e->insert(line));
                }
            }
        }
        else if((p==9||p==10)&&x>=90&&x<710&&y>=240&&y<304){
            basicPanel30=0;
            if(p==10)basicAction51(Transition50::BasicRun,true);
            else basicAction51(Transition50::BasicLoad,true);
        }
        else if(p==1&&x>=60&&x<740){
            if(y>=112&&y<164){
                basicReplace55(DraftAction55::OpenBasic);
            }
            else if(y>=176&&y<228){
                basicPanel30=0;
                setView(FILES);
                fileRoot(1);
            }
            else if(y>=240&&y<292){
                basicReplace55(DraftAction55::LegacyBasic);
            }
        }
        else if(p==2&&x>=60&&x<740){
            if(y>=112&&y<172){
                basicPanel30=0;
                basicSave();
            }
            else if(y>=188&&y<248){
                basicPanel30=0;
                saveDialog1322(true);
            }
        }
        else if(p==3&&x>=24&&x<776&&y>=108&&y<342){
            const unsigned i=unsigned((y-108)/82)*2+unsigned((x-24)/380);
            if(i<Basic8::ExampleCount&&(y-108)%82<70&&(x-24)%380<372){
                basicReplace55(DraftAction55::ExampleBasic,i);
            }
        }
        else if(p>=4&&x>=90&&x<710&&y>=240&&y<304){
            basicPanel30=0;
            if(p==4){
                basicNew();
                if(auto* e=syncBasicEditor34())e->keyboard=true;
            }
            else if(p==5){
                if(auto* e=syncBasicEditor34()){
                    size_t a=EditorRC1::start(e->draft.text,e->draft.cursor),b=EditorRC1::end(e->draft.text,a);
                    if(e->draft.text[b]=='\n')++b;
                    else if(a)--a;
                    basicChanged34(e->replace(a,b,""));
                }
            }
            else if(p==6)basicAction51(Transition50::BasicLoad,true);
            else if(p==7)startBasic();
        }
        return;
    }
    auto* e=syncBasicEditor34();
    if(!e)return;
    using A=EditorAction34;
    switch(tapUnified34(*e,true,x,y,basicChanged34)){
        case A::New:basicReplace55(DraftAction55::NewBasic);
        break;
        case A::Open:openTape46(true,false);
        break;
        case A::Save:openTape46(true,true);
        break;
        case A::Examples:openEditorFiles38(true,true);
        break;
        case A::Advanced:basicPanel30=8;
        break;
        case A::Build:basicCheck30();
        break;
        case A::Load:if(basicActive())basicAction51(Transition50::BasicLoad,true);
        else basicPanel30=9;
        break;
        case A::Run:
        if(basicSending||basicWaitTutor38){
            notice(tr("Chargement en cours","Loading in progress"));
            break;
        }
        if(!basicCanonical34(true))break;
        if(basicActive()){
            basicAction51(Transition50::BasicRun,true);
            break;
        }
        if((basicActive()&&!mex_is_stopped()&&!mex_pending_input()&&BasicList32::prompt(terminal.line(terminal.last())))||(!basicActive()&&!entryKnown&&!strcmp(programName,"TUTOR 1.3")&&!mex_is_stopped()&&!mex_pending_input()&&strstr(terminal.line(terminal.last()),"TUTOR  1.3 >")))basicExecute38(false);
        else basicPanel30=10;
        break;
        case A::Debug:setView(TERM);
        break;
        default:break;
    }
}
