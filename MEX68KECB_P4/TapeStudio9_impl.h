// Virtual source cassettes: NOT a historical cassette protocol or RAM image.
unsigned tapeSlot9=0;
static unsigned tapePage44=0, tapeNext44=0;
static bool tapeMore44=false;
// Modern logical tape positions, not historical transport timing.
static unsigned tapeFace45=0;// 0 legacy, 1 face A, 2 face B
static unsigned tapePosition45[4]{
};
static uint32_t tapeGeneration45=0;
// Reserved prefix avoids reclassifying ordinary legacy archive filenames.
static unsigned tapeOrdinal45(const char* name, unsigned face) {
    if (!name || !face || strlen(name)<13 || strncasecmp(name,"K45",3) ||
    (name[3]!=(face==1?'A':'B') && name[3]!=(face==1?'a':'b')) || name[8]!='_') return 0;
    unsigned n=0;
    for (unsigned i=4;i<=7;++i) {
        if(name[i]<'0'||name[i]>'9') return 0;
        n=n*10+unsigned(name[i]-'0');
    }
    return n;
}
static bool tapeFaceScan45();
char tapePath9[FileBrowser7::PathSize]{
};
// cached read-only observations, never poll internal Flash.
struct TapeSummary135 {
    bool checked=false, readable=false;
    unsigned bytes=0, lines=0;
};
TapeSummary135 tapeSummary135[4]{
};
unsigned tapeConfirmRevision135=0;
// Four visible SD selections. No fallback to a different cassette or Flash.
char tapeSlots37[4][FileBrowser7::PathSize]{
};
bool tapeSourcePath37(const char* path) {
    return FileOps143::projectPath(path) &&
    !strncmp(path,"/MEX68K/tapes/basic/",sizeof("/MEX68K/tapes/basic/")-1) &&
    FileBrowser7::kind(path)==FileBrowser7::Basic;
}
void tapeChoose37(unsigned slot) {
    if(slot>=4) return;
    tapeSlot9=slot;
    ++tapeGeneration45;
    TapeAudio9::stop();
    TapeAudio9::clearSelection();
    snprintf(tapePath9,sizeof tapePath9,"%s",tapeSlots37[slot]);
    tapeConfirm9=0;
}

void tapeSelect9(const char* path) {
    TapeAudio9::stop();
    TapeAudio9::clearSelection();
    memset(tapeSlots37,0,sizeof tapeSlots37);
    memset(tapePosition45,0,sizeof tapePosition45);
    for(auto& summary:tapeSummary135) summary={
    };
    tapeSlot9=0;
    tapePage44=tapeNext44=0;
    tapeMore44=false;
    const char* leaf=strrchr(path,'/');
    const unsigned a=tapeSourcePath37(path)&&leaf?tapeOrdinal45(leaf+1,1):0;
    const unsigned b=tapeSourcePath37(path)&&leaf?tapeOrdinal45(leaf+1,2):0;
    tapeFace45=a?1:b?2:0;
    tapePosition45[0]=a?a:b;
    snprintf(tapeSlots37[0],sizeof tapeSlots37[0],"%s",path);
    snprintf(tapePath9,sizeof tapePath9,"%s",path);
    tapeConfirm9=0;
    ++tapeGeneration45;
    setView(TAPE);
    tape46External(path);
    notice(tapeSourcePath37(path)?tr("Cassette source selectionnee","Source tape selected"):tr("Signal WAV selectionne - non decode","WAV signal selected - not decoded"));
}
void tapeDescribe135(unsigned slot, const char* text, size_t n) {
    auto& summary=tapeSummary135[slot];
    summary={
        true,false,0,0
    };
    if (n<2 || n>Basic8::Capacity || text[n-1] || memchr(text,0,n-1)) return;
    summary.readable=true;
    summary.bytes=unsigned(n-1);
    for (size_t i=0;i<n-1;++i) if(text[i]=='\n') ++summary.lines;
}
bool tapeScan135() {
    if(view!=TAPE || !powerOn || TapeAudio9::playing || basicSending || basicWaitTutor38 ||
    (ready&&!mex_is_stopped()) || !SafeSD::mounted) {
        notice(tr("STOP CPU/audio ; SD requise","STOP CPU/audio; SD required"));
        return false;
    }
    if(tapeFace45) return tapeFaceScan45();
    memset(tapePosition45,0,sizeof tapePosition45);
    memset(tapeSlots37,0,sizeof tapeSlots37);
    for(auto& summary:tapeSummary135) summary={
        true,false,0,0
    };
    char buf[Basic8::Capacity+2];
    unsigned slot=0;
    // Bound enumeration; the full SD explorer remains available for other files.
    unsigned skip=tapePage44;
    for(;skip<tapePage44+128 && slot<4;++skip) {
        SafeSD::Entry entry{
        };
        if(!SafeSD::list("/MEX68K/tapes/basic",&entry,1,skip,true)) break;
        if(entry.directory || FileBrowser7::kind(entry.name)!=FileBrowser7::Basic || tapeOrdinal45(entry.name,1) || tapeOrdinal45(entry.name,2)) continue;
        char path[FileBrowser7::PathSize];
        if(!FileBrowser7::join("/MEX68K/tapes/basic",entry.name,path,sizeof path) || !tapeSourcePath37(path)) continue;
        size_t n=0;
        if(!SafeSD::readText(path,buf,sizeof buf,n)) continue;
        tapeDescribe135(slot,buf,n+1);
        if(!tapeSummary135[slot].readable) continue;
        snprintf(tapeSlots37[slot],sizeof tapeSlots37[slot],"%s",path);
        ++slot;
    }
    tapeNext44=skip;
    SafeSD::Entry next{
    };
    tapeMore44=SafeSD::list("/MEX68K/tapes/basic",&next,1,skip,true)>0;
    tapeChoose37(0);
    notice(tr("Catalogue SD : sources BASIC, pas une bande FSK","SD catalog: BASIC sources, not an FSK tape"));
    return true;
}
// A face is a logical collection of independent BASIC source files, not a
// historical signal. A complete directory snapshot is required for appending.
// Use transient PSRAM only: no 70 KiB stack buffer, no repeated FAT walks.
struct TapeIndex45 {
    static constexpr unsigned Limit=256;
    SafeSD::Entry entries[Limit+1]{
    };
    unsigned ord[Limit]{
    }, order[Limit]{
    }, count=0, ordered=0, highest=0;
    uint8_t used[1250]{
    };
    char source[Basic8::Capacity+2]{
    };
};
struct TapeIndexLease45 {
    TapeIndex45* index=nullptr;
    TapeIndexLease45() {
        void* p=heap_caps_malloc(sizeof(TapeIndex45),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if(p)index=new(p) TapeIndex45{
        };
    }
    ~TapeIndexLease45(){
        if(index)heap_caps_free(index);
    }
    TapeIndexLease45(const TapeIndexLease45&)=delete;
    TapeIndexLease45& operator=(const TapeIndexLease45&)=delete;
};
static bool readTapeIndex45(TapeIndex45* idx) {
    if(!idx){
        notice(tr("Memoire PSRAM insuffisante","Not enough PSRAM"));
        return false;
    }
    bool complete=false;
    idx->count=SafeSD::list("/MEX68K/tapes/basic",idx->entries,TapeIndex45::Limit+1,0,true,&complete);
    if(idx->count>TapeIndex45::Limit){
        notice(tr("Catalogue trop grand (256)","Catalog too large (256)"));
        return false;
    }
    if(!complete){
        notice(tr("Lecture catalogue impossible","Catalog read failed"));
        return false;
    }
    for(unsigned i=0;i<idx->count;++i) {
        const auto& e=idx->entries[i];
        const unsigned n=tapeOrdinal45(e.name,tapeFace45);
        if(!n)continue;
        // Reserve pending/unknown filenames too. A duplicate is ambiguous.
        if(idx->used[n/8]&(1u<<(n%8))){
            notice(tr("Position K7 dupliquee","Duplicate tape position"));
            return false;
        }
        idx->used[n/8]|=1u<<(n%8);
        if(n>idx->highest)idx->highest=n;
        if(e.directory||FileBrowser7::kind(e.name)!=FileBrowser7::Basic)continue;
        idx->ord[i]=n;
        idx->order[idx->ordered++]=i;
    }
    std::sort(idx->order,idx->order+idx->ordered,[idx](unsigned a,unsigned b){return idx->ord[a]<idx->ord[b];});
    return true;
}
static bool tapeShowFace45(bool previous) {
    TapeIndexLease45 lease;
    auto* idx=lease.index;
    if(!readTapeIndex45(idx))return false;
    unsigned first=0;
    while(first<idx->ordered&&idx->ord[idx->order[first]]<=tapePage44)++first;
    if(previous) {
        first=first>=4?first-4:0;
        tapePage44=first?idx->ord[idx->order[first-1]]:0;
    }
    memset(tapeSlots37,0,sizeof tapeSlots37);
    memset(tapePosition45,0,sizeof tapePosition45);
    tapeNext44=tapePage44;
    tapeMore44=first+4<idx->ordered;
    for(unsigned j=0;j<4;++j) {
        tapeSummary135[j]={
            true,false,0,0
        };
        if(first+j>=idx->ordered)continue;
        const unsigned i=idx->order[first+j];
        tapePosition45[j]=idx->ord[i];
        tapeNext44=idx->ord[i];
        if(!FileBrowser7::join("/MEX68K/tapes/basic",idx->entries[i].name,tapeSlots37[j],sizeof tapeSlots37[j])||!tapeSourcePath37(tapeSlots37[j]))continue;
        size_t n=0;
        if(SafeSD::readText(tapeSlots37[j],idx->source,sizeof idx->source,n))tapeDescribe135(j,idx->source,n+1);
    }
    tapeChoose37(0);
    notice(tr("Positions logiques - duree FSK inconnue","Logical positions - FSK duration unknown"));
    return true;
}
static bool tapeFaceScan45(){
    return tapeShowFace45(false);
}
static bool tapeFaceSelect45(unsigned face) {
    if(face>2)return false;
    const unsigned old=tapeFace45,page=tapePage44;
    tapeFace45=face;
    tapePage44=0;
    tapeConfirm9=0;
    if(tapeScan135())return true;
    tapeFace45=old;
    tapePage44=page;
    return false;
}
static bool tapePrevious45() {
    if(view!=TAPE||!tapeFace45||!tapePage44||!powerOn||!SafeSD::mounted||
    TapeAudio9::playing||basicSending||basicWaitTutor38||(ready&&!mex_is_stopped()))return false;
    return tapeShowFace45(true);
}
static unsigned tapeAllocate45() {
    TapeIndexLease45 lease;
    const auto* idx=lease.index;
    if(!readTapeIndex45(lease.index))return 0;
    return idx->count<TapeIndex45::Limit&&idx->highest<9999?idx->highest+1:0;
}
bool tapeSave9(){
    if(view!=TAPE||!powerOn||TapeAudio9::playing||basicSending||basicWaitTutor38||(ready&&!mex_is_stopped())){
        notice(tr("Arreter CPU et audio avant sauvegarde","Stop CPU and audio before saving"));
        return false;
    }
    const char* canonical=basicCanonical34();
    if(!canonical||!*canonical){
        notice(tr("Source BASIC vide ou invalide","BASIC source empty or invalid"));
        return false;
    }
    char path[100],stem[31]{
    };
    unsigned pos=0;
    const char* original=basicName32;
    if(tapeOrdinal45(original,1)||tapeOrdinal45(original,2))original+=9;
    for(const char* p=original;*p&&*p!='.'&&pos<30;++p){
        const char c=*p;
        stem[pos++]=SafeSource1322::letterDigit(c)||c=='_'||c=='-'?c:'_';
    }
    if(!pos)strcpy(stem,"PROGRAM");
    unsigned ordinal=0;
    if(tapeFace45) {
        ordinal=tapeAllocate45();
        if(!ordinal){
            notice(tr("Position indisponible","Position unavailable"));
            return false;
        }
        snprintf(path,sizeof path,"/MEX68K/tapes/basic/K45%c%04u_%.25s.BAS",tapeFace45==1?'A':'B',ordinal,stem);
    }
    else snprintf(path,sizeof path,"/MEX68K/tapes/basic/%s_%08lX.BAS",stem,(unsigned long)millis());
    if(!SafeSD::saveNewSource(path,canonical,strlen(canonical))){
        notice(tr("Sauvegarde SD refusee : dossier ou nom existant","SD tape save refused: folder or collision"));
        return false;
    }
    if(tapeFace45) {
        // Refresh the actual catalog, showing the newly appended item.
        tapePage44=ordinal-1;
        if(!tapeScan135()) {
            memset(tapeSlots37,0,sizeof tapeSlots37);
            memset(tapePosition45,0,sizeof tapePosition45);
            for(auto& summary:tapeSummary135) summary={
            };
            tapeNext44=tapePage44;
            tapeMore44=false;
            tapeSlot9=0;
        }
    }
    snprintf(tapeSlots37[tapeSlot9],sizeof tapeSlots37[tapeSlot9],"%s",path);
    tapeChoose37(tapeSlot9);
    tapeDescribe135(tapeSlot9,canonical,strlen(canonical)+1);
    tapePosition45[tapeSlot9]=ordinal;
    notice(tr("Source sauvegardee ; RAM inchangee","Virtual source tape saved | RAM unchanged"));
    return true;
}
bool tapeLoad9(){
    if(view!=TAPE||!powerOn||TapeAudio9::playing||basicSending||basicWaitTutor38||(ready&&!mex_is_stopped())){
        notice(tr("Arreter CPU, audio et transfert","Stop CPU, audio and transfer first"));
        return false;
    }
    char buf[Basic8::Capacity+2];
    size_t n=0;
    if(!tapeSourcePath37(tapePath9) || !SafeSD::readText(tapePath9,buf,sizeof buf,n) || !n || memchr(buf,0,n)) {
        notice(tr("Choisir une cassette source SD","Select an SD source tape"));
        return false;
    }
    if(!importBasic8(buf)) return false;
    basicOpened32(strrchr(tapePath9,'/')+1,tapePath9);
    return true;
}
bool tapePlay9(){
    if(view!=TAPE||!powerOn||!tapePath9[0]||basicSending||(ready&&!mex_is_stopped())){
        notice(tr("Choisir WAV et arreter CPU","Select WAV and stop CPU first"));
        return false;
    }
    bool ok=TapeAudio9::play(tapePath9);
    notice(TapeAudio9::status);
    return ok;
}
bool tapeSeek15(unsigned percent) {
    if (view!=TAPE || !powerOn || !tapePath9[0] || basicSending ||
    TapeAudio9::playing || (ready&&!mex_is_stopped())) {
        notice(tr("STOP CPU/audio ; choisir WAV","STOP CPU/audio; choose WAV"));
        return false;
    }
    const bool ok=TapeAudio9::inspect(tapePath9,percent);
    notice(TapeAudio9::status);
    return ok;
}
bool tapeVerify16(){
    if(view!=TAPE||!powerOn||basicSending||TapeAudio9::playing||(ready&&!mex_is_stopped())){
        notice(tr("Arreter le CPU","STOP CPU first"));
        return false;
    }
    char buf[Basic8::Capacity+2];
    size_t n=0;
    const char* canonical=basicCanonical34();
    if(!canonical)return false;
    const bool ok=tapeSourcePath37(tapePath9)&&SafeSD::readText(tapePath9,buf,sizeof buf,n)&&n==strlen(canonical)&&!memcmp(buf,canonical,n);
    notice(ok?tr("VERIFICATION OK - source identique","VERIFY OK - identical source"):tr("VERIFICATION ECHEC - source differente / K7 vide","VERIFY FAILED - different source / empty tape"));
    return ok;
}
// separate catalogue and audio presentation. Existing storage format retained.
static bool tapePauseFor451() {
    if(!powerOn || basicSending || basicWaitTutor38 || TapeAudio9::playing) {
        notice(tr("Terminer le transfert ou arreter la lecture","Finish transfer or stop playback"));
        return false;
    }
    if(ready&&!mex_is_stopped())mex_pause();
    return true;
}
void drawTape9(){
    const bool wav=FileBrowser7::kind(tapePath9)==FileBrowser7::Wav;
    button(14,55,120,34,tr("Archives","Archives"),tapeFace45==0?green:panel);
    button(140,55,120,34,tr("Face A","Side A"),tapeFace45==1?green:panel);
    button(266,55,120,34,tr("Face B","Side B"),tapeFace45==2?green:panel);
    button(400,55,182,34,tr("Actualiser","Refresh"));
    button(588,55,198,34,tr("Fichiers audio","Audio files"));
    // Vintage cassette panel. Index is logical, not fabricated tape time.
    rect_arrondi(14,99,270,190,10,rgb(173,171,157));
    rect_arrondi(27,110,244,55,4,rgb(224,214,185));
    TypeUI::label(29,111,240,26,"MOTOROLA",black,POLICE_22);
    TypeUI::label(29,137,240,25,tapeFace45==1?"FACE A":tapeFace45==2?"FACE B":tr("ARCHIVES","ARCHIVES"),black,POLICE_18);
    rect_arrondi(30,176,238,58,8,rgb(43,48,48));
    for(int x : {65,233}) {
        disque(x,205,23,rgb(188,174,143));
        disque(x,205,12,rgb(38,42,45));
        anneau(x,205,19,2,rgb(230,220,191));
    }
    rect_arrondi(100,187,98,35,3,rgb(14,24,26));
    char index[16];
    if(wav)snprintf(index,sizeof index,"WAV");
    else if(!tapeSlots37[tapeSlot9][0])snprintf(index,sizeof index,"----");
    else snprintf(index,sizeof index,"%04u",tapeFace45?tapePosition45[tapeSlot9]:tapeSlot9+1);
    TypeUI::label(100,187,98,35,index,mint,POLICE_22);
    TypeUI::label(24,245,250,35,wav?tr("Audio uniquement","Audio only"):tr("Repere logique","Logical index"),black,POLICE_18);
    rect_arrondi(298,99,488,190,7,panel);
    TypeUI::bounded(310,105,465,wav?tr("Fichier audio selectionne","Selected audio file"):tr("Programmes enregistres","Recorded programs"),mint,POLICE_22);
    for(unsigned i=0;i<4;++i){
        const char* name=strrchr(tapeSlots37[i],'/');
        name=name?name+1:"";
        if(tapeFace45&&tapeOrdinal45(name,tapeFace45))name+=9;
        char row[160];
        if(*name&&tapeSummary135[i].readable)snprintf(row,sizeof row,"%04u  %s  | %u B",tapeFace45?tapePosition45[i]:i+1,name,tapeSummary135[i].bytes);
        else if(*name)snprintf(row,sizeof row,"%s",name);
        else snprintf(row,sizeof row,"%s",i==0?tr("Aucun programme sur cette page","No program on this page"):"");
        if(*name&&i==tapeSlot9)rect_arrondi(304,137+i*36,476,34,4,green);
        TypeUI::bounded(312,143+i*36,462,row,white,POLICE_18);
    }
    button(298,295,150,33,tr("Debut","First"));
    button(454,295,150,33,tr("Precedent","Previous"),tapeFace45&&tapePage44?blue:panel);
    button(610,295,176,33,tr("Suivant","Next"),tapeMore44?blue:panel);
    char source[130];
    snprintf(source,sizeof source,"%s: %.65s",tr("Source BASIC courante","Current BASIC source"),basicName32);
    TypeUI::bounded(14,335,772,source,amber,POLICE_18);
    button(14,361,250,44,wav?tr("Lire audio","Play audio"):tr("Enregistrer BASIC","Save BASIC"),green);
    button(274,361,250,44,wav?tr("Arreter audio","Stop audio"):tr("Ouvrir BASIC","Open BASIC"));
    button(534,361,252,44,wav?tr("Retour au debut","Rewind"):tr("Verifier source","Verify source"));
    button(14,411,270,34,"Studio BASIC");
    TypeUI::bounded(298,419,488,tr("Archives SD / FSK historique indisponible","SD archives / historical FSK unavailable"),mint,POLICE_16);
}
void tapTape9(int x,int y){
    if(tapeConfirm9&&millis()-tapeConfirmAt9>5000)tapeConfirm9=0;
    if(y>=55&&y<89){
        if(x>=14&&x<386){
            if(tapePauseFor451())tapeFaceSelect45(x<140?0:x<266?1:2);
        }
        else if(x>=400&&x<582){
            if(tapePauseFor451())tapeFaceSelect45(tapeFace45);
        }
        else if(x>=588&&x<786){
            setView(FILES);
            fileRoot(3);
        }
        return;
    }
    if(x>=304&&x<780&&y>=137&&y<281){
        unsigned i=(y-137)/36;
        if(tapeSlots37[i][0])tapeChoose37(i);
        return;
    }
    if(y>=295&&y<328&&x>=298&&x<786){
        if(!tapePauseFor451())return;
        if(x<448)tapeFaceSelect45(tapeFace45);
        else if(x>=454&&x<604)tapePrevious45();
        else if(x>=610&&tapeMore44){
            unsigned old=tapePage44;
            tapePage44=tapeNext44;
            if(!tapeScan135())tapePage44=old;
        }
        return;
    }
    if(y>=361&&y<405){
        if(FileBrowser7::kind(tapePath9)==FileBrowser7::Wav){
            if(x<264){
                if(tapePauseFor451())tapePlay9();
            }
            else if(x<524)TapeAudio9::stop();
            else if(tapePauseFor451())tapeSeek15(0);
            return;
        }
        if(x>=534){
            if(tapePauseFor451())tapeVerify16();
            return;
        }
        int op=x<264?1:2;
        if(op==2&&!tapeSlots37[tapeSlot9][0]){
            notice(tr("Choisir un programme","Select a program"));
            return;
        }
        if(tapeConfirm9==op&&tapeConfirmRevision135==basicDraft.revision){
            tapeConfirm9=0;
            if(!tapePauseFor451())return;
            if(op==1)tapeSave9();
            else tapeLoad9();
        }
        else{
            tapeConfirm9=op;
            tapeConfirmRevision135=basicDraft.revision;
            tapeConfirmAt9=millis();
            notice(op==1?tr("Confirmer : retoucher Enregistrer","Confirm: tap Save again"):tr("Confirmer : remplacer le brouillon BASIC","Confirm: replace BASIC draft"));
        }
        return;
    }
    tapeConfirm9=0;
    if(y>=411&&y<445&&x<284)setView(BASIC);
}
