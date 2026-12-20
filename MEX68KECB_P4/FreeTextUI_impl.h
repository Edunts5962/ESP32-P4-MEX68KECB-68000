// StudioButtons and editor geometry; MC68000-specific tokens and loading.
#include "UnifiedEditor34.h"
const PoliceAA& freeFont(){
    return editorFont34(*freeEditor);
}
int freePitch(){
    return editorPitch34(*freeEditor);
}
int freeCell(){
    return editorCell34(*freeEditor);
}
unsigned freeVisible(){
    return editorVisible34(*freeEditor);
}
unsigned freeCols(){
    return editorCols34(*freeEditor);
}
void freeReveal(){
    freeEditor->reveal(freeVisible(),freeCols());
    dirty=true;
}
void freeChanged(bool ok){
    if(ok){
        freeResult={
        };
        asm32.edited();
        freeReveal();
        notice(tr("Source modifiee","Source modified"));
    }
    else notice(tr("Action impossible / limite 8192","Action unavailable / 8192 limit"));
}
void freeZoom(int dir){
    freeEditor->zoom=unsigned(max(0,min(4,int(freeEditor->zoom)+dir)));
    freeReveal();
}
void openFreeEditor(){
    if(!ensureFreeEditor()){
        notice(tr("Memoire PSRAM insuffisante pour editeur","PSRAM editor allocation failed"));
        return;
    }
    freeMode=true;
    freeReveal();
}
unsigned freeAddressLine(unsigned pc) {
    if (!ready || !mex_is_stopped() || !loadedMapValid || !loadedSource33) return 0;
    char ins[128];
    const unsigned len=mex_disassemble(pc,ins);
    return loadedSource33->line(pc,len,[](unsigned a){return mex_peek(a);});
}
unsigned loadedPCLine33(){
    return ready?freeAddressLine(mex_reg(MEX_PC)):0;
}
// Do not highlight the line of A inside an unrelated draft B.
unsigned freePCLine(){
    return asm32.matches()?loadedPCLine33():0;
}
bool freeBuild(bool load, bool enterDebug){
    if(load&&protectBasic49())return false;
    if(asmProfile42){
        notice(tr("Profil historique : utiliser Processus ASM","Historical profile: use ASM process"));
        return false;
    }
    if(!ensureFreeEditor()||!srecData||!seen){
        notice(tr("Memoire PSRAM ASM indisponible","ASM PSRAM unavailable"));
        return false;
    }
    if (!load) {
        asm32.assembled(false);
        if (!sourceMap) sourceMap=static_cast<uint16_t*>(heap_caps_malloc(8192u*sizeof(uint16_t),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
        if (!sourceMap) {
            notice(tr("Memoire assembleur indisponible","Assembler memory unavailable"));
            return false;
        }
        if(!mex_assemble_text_mapped(freeEditor->draft.text,srecData,seen,&freeResult,sourceMap,8192)){
            if(freeResult.line){
                freeEditor->draft.mark=false;
                freeEditor->go(freeResult.line-1,0);
                freeReveal();
            }
            char b[160];
            snprintf(b,sizeof b,"ASM L%u: %.125s",freeResult.line,freeResult.error);
            for(char* p=b;*p;++p)if(*p=='\n'||*p=='\r')*p=' ';
            notice(b);
            return false;
        }
        asm32.assembled(true);
        char b[100];
        snprintf(b,sizeof b,"ASM OK: %u B | $%04X",freeResult.bytes,freeResult.entry);
        notice(b);
        return true;
    }
    if(!asm32.canLoad()){
        notice(tr("Assembler la source d'abord","Assemble the source first"));
        return false;
    }
    if(!ready||!mex_is_stopped()){
        notice(tr("Arreter le processeur","Stop the processor"));
        return false;
    }
    if (!loadedSource33) {
        void* p=heap_caps_malloc(sizeof(LoadedSource33),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if (!p) {
            notice(tr("Memoire PSRAM pour instantane indisponible","ASM snapshot PSRAM unavailable"));
            return false;
        }
        loadedSource33=new(p) LoadedSource33;
    }
    if(!loadObject52(srecData,seen,freeResult.span,freeResult.entry)){
        forgetRam32();
        notice(tr("Chargement ASM refuse","ASM load refused"));
        return false;
    }
    loadedSource33->capture(freeEditor->draft.text,sourceMap,srecData,seen,freeResult.span);
    entryKnown=true;
    entryAsmMap41=true;
    entryPC=freeResult.entry;
    mem=entryPC&0xfffff0u;
    debugCompare=false;
    loadedMapValid=true;
    asm32.installed();
    basicLoadedKnown32=false;
    ramUncertain32=false;
    snprintf(programName,sizeof programName,"%.75s",freeEditor->draft.name);
    disFollow=true;
    doubleRow=-1;
    if(enterDebug)setView(DEBUG);
    else{
        freeEditor->keyboard=false;
        freeReveal();
    }
    notice(tr("Programme charge | STOP","Program loaded | STOP"));
    return true;
}
bool runCurrent32(bool run) {
    if(asmProfile42){
        notice(tr("Profil historique : utiliser le terminal / DEBUG","Historical profile: use terminal / DEBUG"));
        return false;
    }
    if (!ready || !mex_is_stopped() || !asm32.matches() || !loadedMapValid || ramUncertain32) {
        notice(tr("Charger la source actuelle en RAM","Load the current source into RAM"));
        return false;
    }
    if (!loadedSource33 || !loadedSource33->intact([](unsigned a){return mex_peek(a);})) {
        forgetRam32();
        notice(tr("RAM modifiee : recharger","RAM changed: reload"));
        return false;
    }
    setView(DEBUG);
    if (run) {
        captureDebugBefore();
        debugCompare=mex_resume();
        if(!debugCompare){
            notice(tr("Execution refusee","Run refused"));
            return false;
        }
        notice("RUN");
    }
    return true;
}

bool prepareAsm38(bool run, bool loadOnly=false) {
    if(protectBasic49())return false;
    if(!ready||!powerOn||basicSending||basicWaitTutor38){
        notice(tr("Carte indisponible ou transfert actif","Board unavailable or transfer active"));
        return false;
    }
    if(!freeBuild(false,false))return false;
    if(!mex_is_stopped())mex_pause();
    if(!freeBuild(true,false))return false;
    if(loadOnly)return true;
    if(!runCurrent32(run))return false;
    notice(run?tr("Programme en cours","Program running"):tr("Pret pour le premier STEP","Ready for first STEP"));
    return true;
}
void freeScroll(int n){
    auto& e=*freeEditor;
    int last=max(0,int(e.rows())-int(freeVisible()));
    e.top=unsigned(max(0,min(last,int(e.top)+n)));
    dirty=true;
}
const char* freeKeys(){
    return freeEditor&&freeEditor->lower?"1234567890qwertyuiopasdfghjkl,zxcvbnm();":"1234567890QWERTYUIOPASDFGHJKL,ZXCVBNM();";
}
const char* const freeSymbols[]={
    ":",",","(",")",";","'","+","-","$","_","ORG ","EQU ","DC.W ","DS.B ","MOVE ","JMP ","BRA ","JSR ","RTS","STOP ","\t","#","D0","A0","(A0)","(A7)","MOVEQ ","ADDQ ","NOP","DBRA ",".","/","*","=","\"","?","!","%","[","]"
};
void studioBtn(int x,int y,int w,int h,const char* label,uint16_t color=blue){
    rect_arrondi(x,y,w,h,5,color);
    TypeUI::label(x,y,w,h,label,white,POLICE_22);
}
bool studioHit(int x,int y,int bx,int by,int w,int h){
    return x>=bx&&x<bx+w&&y>=by&&y<by+h;
}
#include "UnifiedEditor34_impl.h"
int studioModal=0,studioSlot=-1,studioExample=0;
static bool academyBuiltin57=false;
unsigned academyPage10=0;
bool studioModalSym=false,studioSaveMode=false,studioConfirm=false;
static TextHistory43<80> inputHistory43;
char studioInput[80]{
},studioQuery[80]{
},studioReplacement[80]{
};
char studioNames[8][80]{
};
void studioScan(){
    if(!studioRecord)return;
    for(unsigned i=0;i<8;i++){
        studioNames[i][0]=0;
        size_t n=0;
        if(studioStore.load(i+1,studioRecord,sizeof(*studioRecord),n)&&n==sizeof(*studioRecord)&&StudioDraft42::valid(*studioRecord))snprintf(studioNames[i],80,"%s",studioRecord->name);
    }
}
void studioPersistTick(bool force=false,bool shutdown=false){
    // user programs are saved only by an explicit SD operation.
    (void)force;
    (void)shutdown;
}

bool useLastFolder26=false;
static unsigned saveSkip36=0;
static SafeSD::Entry saveRows36[6];
static unsigned saveCount36=0;
static bool saveMore36=false;
static const char* saveRoot36(){
    return view==BASIC?"/MEX68K/basic":"/MEX68K/asm";
}
static void saveList36(){
    if(!saveFolder32[0])snprintf(saveFolder32,sizeof saveFolder32,"%s",saveRoot36());
    // list() returns files as well; compact directory rows locally; bounded scan.
    saveCount36=0;
    saveMore36=false;
    unsigned seen=0;
    SafeSD::Entry batch[6];
    for(unsigned offset=0;offset<1024;offset+=6){
        bool complete=false;
        unsigned n=SafeSD::list(saveFolder32,batch,6,offset,true,&complete);
        for(unsigned i=0;i<n;++i)if(batch[i].directory){
            char checked[FileBrowser7::PathSize];
            if(!FileOps143::folderDestination(saveFolder32,batch[i].name,checked,sizeof checked))continue;
            if(seen++<saveSkip36)continue;
            if(saveCount36==6){
                saveMore36=true;
                return;
            }
            saveRows36[saveCount36++]=batch[i];
        }
        if(complete||n<6)return;
    }
}

void studioDialog(int m){
    inputHistory43.clear();
    saveFolder32[0]=0;
    useLastFolder26=false;
    studioModal=m;
    if(m==17||m==19||m==21)captureMutation58();
    if(m==9){
        academyPage10=0;
        academyBuiltin57=false;
    }
    studioConfirm=false;
    studioModalSym=false;
    studioInput[0]=0;
    dirty=true;
}
void studioLibrary(bool save){
    if(save){
        notice(tr("Carte SD uniquement","SD only"));
        return;
    }
    studioSaveMode=false;
    if(!studioStore.mounted){
        studioDialog(14);
        return;
    }
    studioScan();
    studioDialog(4);
}
bool studioOpenSlot(unsigned i){
    size_t n=0;
    if(i>=8||!ensureFreeEditor()||!studioRecord||!studioStore.load(i+1,studioRecord,sizeof(*studioRecord),n)||n!=sizeof(*studioRecord)||!StudioDraft42::unpack(*studioRecord,*freeEditor))return false;
    sourceSDPath[0]=0;
    freeChanged(true);
    asm32.stored();
    studioModal=0;
    setView(ASM);
    notice(tr("Source Flash ouverte ; RAM inchangee","Flash source opened | RAM unchanged"));
    return true;
}
bool studioSaveSlot(unsigned i,const char* name){
    if(i>=8||!studioRecord||!ensureFreeEditor()||!StudioDraft42::nameValid(name))return false;
    StudioDraft42::pack(*studioRecord,*freeEditor);
    snprintf(studioRecord->name,sizeof studioRecord->name,"%s",name);
    if(!tracedSave(i+1,studioRecord,sizeof(*studioRecord)))return false;
    if(strcmp(freeEditor->draft.name,name))asm32.edited();
    snprintf(freeEditor->draft.name,sizeof freeEditor->draft.name,"%s",name);
    sourceSDPath[0]=0;
    asm32.stored();
    studioPersistTick(true);
    studioScan();
    return true;
}
bool studioReadSlot(unsigned i) {
    size_t n=0;
    return i<8&&studioRecord&&studioStore.load(i+1,studioRecord,sizeof(*studioRecord),n)&&n==sizeof(*studioRecord)&&StudioDraft42::valid(*studioRecord);
}
bool studioRenameSlot(unsigned i,const char* name) {
    if(!StudioDraft42::nameValid(name)||!studioReadSlot(i))return false;
    snprintf(studioRecord->name,sizeof studioRecord->name,"%s",name);
    if(!tracedSave(i+1,studioRecord,sizeof(*studioRecord)))return false;
    studioScan();
    return true;
}
bool studioCopySlot(unsigned from,unsigned to) {
    if(to>=8||from==to||!studioReadSlot(from)||studioNames[to][0])return false;
    if(!tracedSave(to+1,studioRecord,sizeof(*studioRecord)))return false;
    studioScan();
    return true;
}
bool studioDeleteSlot(unsigned i) {
    if(i>=8||!studioNames[i][0]||!tracedSave(i+1,nullptr,0))return false;
    studioScan();
    return true;
}
bool studioOpenExample(unsigned i,bool builtin=false){
    if(i>=studioExampleCount)return false;
    const auto& ex=studioExamples42[i];
    char path[FileBrowser7::PathSize];
    size_t size=0;
    if(builtin){
        if(!importFree(ex.source,ex.name))return false;
        studioExample=i;
        studioModal=0;
        setView(ASM);
        notice(tr("Exemple integre ouvert - RAM inchangee","Built-in example opened - RAM unchanged"));
        return true;
    }
    if(!FileBrowser7::join("/MEX68K/examples/asm",ex.name,path,sizeof path)||!textBuffer||!SafeSD::readText(path,textBuffer,8193,size)){
        notice(tr("Exemple absent sur SD","SD example missing"));
        return false;
    }
    if(importFree(textBuffer,ex.name)){
        studioExample=i;
        studioModal=0;
        setView(ASM);
        notice(en?ex.en:ex.fr);
        return true;
    }
    return false;
}
// Explicit Academy observations only: no CPU step, write, reset or storage.
Academy136::Progress academyProgress136;
char academyResult136[160]{
};
int academyLast136=-1;
bool academyCheck136(int expectedLesson=-1,bool loadedOnly47=false){
    auto report=[](const char* text){
        snprintf(academyResult136,sizeof academyResult136,"%s",text);
        notice(text);
        return false;
    };
    academyLast136=-1;
    if(!ready||!mex_is_stopped()||basicSending||TapeAudio9::playing)
    return report(tr("Attendre la fin de l'instruction ou du transfert.","Wait for the instruction or transfer to finish."));
    if(!loadedMapValid||!loadedSource33||(!loadedOnly47&&(!asm32.matches()||!freeEditor)))
    return report(tr("Academy : charger un exemple ASM intact","Academy: load an intact ASM example"));
    int lesson=-1;
    for(unsigned i=0;i<studioExampleCount;++i){
        const auto& ex=studioExamples42[i];
        if(loadedOnly47?(!strcmp(programName,ex.name)&&!strcmp(loadedSource33->text,ex.source)):(!strcmp(freeEditor->draft.name,ex.name)&&!strcmp(freeEditor->draft.text,ex.source))){
            lesson=int(i);
            break;
        }
    }
    if(lesson<0||strcmp(programName,studioExamples42[lesson].name))
    return report(tr("Academy : source originale requise","Academy: original source required"));
    if(expectedLesson>=0&&lesson!=expectedLesson)return report(tr("Academy : charger l’exercice selectionne","Academy: load the selected lesson"));
    academyLast136=lesson;
    const unsigned pc=mex_reg(MEX_PC);
    if(*mex_fault()||!freeAddressLine(pc)||mex_peek(pc)!=0x60||mex_peek(pc+1)!=0xfe)
    return report(tr("Academy : STEP jusqu'a FIN (BRA.S FIN), puis STOP","Academy: STEP to FIN (BRA.S FIN), then STOP"));
    if(!loadedSource33->intact([](unsigned a){return mex_peek(a);}))
    return report(tr("Academy : image RAM modifiee","Academy: RAM image modified"));
    const auto& ref=Academy136::lessons[lesson];
    for(unsigned i=0;i<ref.count;++i){
        const auto& c=ref.checks[i];
        uint32_t actual=0;
        if(!Academy136::matches(c,actual)){
            char label[16], reg[8], result[160];
            if(c.target<=MEX_SSP) snprintf(label,sizeof label,"%s",regName(c.target,reg));
            else snprintf(label,sizeof label,"$%06X",c.target);
            snprintf(result,sizeof result,"%02d %s: %08lX != %08lX (mask %08lX)",lesson+1,label,(unsigned long)actual,(unsigned long)c.expected,(unsigned long)c.mask);
            return report(result);
        }
    }
    if(!academyProgress136.passed[lesson]) {
        academyProgress136.record(unsigned(lesson));
        workspace141.mark(2,millis());
    }
    char result[160];
    snprintf(result,sizeof result, "Academy %02d OK | %u/74",lesson+1,academyProgress136.count());
    snprintf(academyResult136,sizeof academyResult136,"%s",result);
    notice(result);
    return true;
}
void studioLine(bool erase){
    auto&e=*freeEditor;
    size_t a=EditorRC1::start(e.draft.text,e.draft.cursor),b=EditorRC1::end(e.draft.text,a);
    if(erase){
        if(e.draft.text[b]=='\n')++b;
        else if(a)--a;
        freeChanged(e.replace(a,b,""));
    }
    else freeChanged(e.replace(b,b,"\n"));
}
unsigned loadedTop33=0;
void openLoadedSource33(unsigned l){
    loadedTop33=l>4?l-4:0;
    studioModal=27;
    dirty=true;
}
void drawLoadedSource33(){
    rect(12,75,776,399,studioDark);
    char label[120];
    snprintf(label,sizeof label,"%s: %.60s",tr("Source RAM","RAM source"),programName);
    TypeUI::bounded(24,86,630,label,mint,POLICE_22);
    studioBtn(670,78,100,36,tr("Retour","Back"));
    if (!loadedMapValid || !loadedSource33) {
        TypeUI::bounded(24,150,740,tr("Source non identifiee","Source unidentified"),amber,POLICE_22);
        return;
    }
    const unsigned pcLine=loadedPCLine33();
    const char* text=loadedSource33->text;
    size_t pos=0;
    unsigned line=1;
    while (line<=loadedTop33 && text[pos]) if (text[pos++]=='\n') ++line;
    for (unsigned i=0;i<11 && (text[pos] || line==1);++i,++line) {
        size_t end=EditorRC1::end(text,pos);
        int y=125+int(i)*25;
        if (line==pcLine) rect(24,y,744,25,green);
        snprintf(label,sizeof label,"%u",line);
        TypeUI::bounded(30,y+2,58,label,muted,POLICE_16);
        snprintf(label,sizeof label,"%.*s",int(end-pos),text+pos);
        TypeUI::bounded(90,y,672,label,white,POLICE_18);
        if (!text[end]) break;
        pos=end+1;
    }
    studioBtn(24,408,170,42,"UP");
    studioBtn(204,408,170,42,"DOWN");
    studioBtn(384,408,170,42,"PC");
    studioBtn(564,408,206,42,tr("Entree visuelle","View entry"));
}
void drawStudioModal(){
    if(studioModal==27){
        drawLoadedSource33();
        return;
    }
    if(studioModal==28){
        rect(12,75,776,399,studioDark);
        title(24,86,tr("Dossier de sauvegarde","Save folder"),mint);
        TypeUI::bounded(24,120,746,saveFolder32,mint,POLICE_16);
        for(unsigned i=0;i<saveCount36;++i)studioBtn(24,150+i*38,746,35,saveRows36[i].name);
        studioBtn(24,384,145,38,tr("Parent","Parent"));
        studioBtn(175,384,100,38,"^");
        studioBtn(281,384,100,38,"v");
        studioBtn(388,384,382,38,tr("Choisir ce dossier","Choose this folder"),green);
        return;
    }
    rect(12,75,776,399,studioDark);
    const char* name=studioModal==21?tr("Gestion fichiers / dossiers","Manage files / folders"):studioModal==22?tr("Nouveau dossier","New folder"):studioModal==23?tr("Renommer fichier","Rename file"):studioModal==24?tr("Supprimer fichier","Delete file"):studioModal==25?tr("Recuperer copie : nom final","Recover copy: final name"):studioModal==20?tr("Enregistrer un programme","Save a program"):studioModal==19?tr("Copie binaire SD - nouveau nom","Binary SD copy - new name"):studioModal==26?tr("Recuperer source : nom final","Recover source: final name"):(studioModal==18||studioModal==26)?tr("Enregistrer sous SD (nouveau fichier)","Save as SD (new file)"):studioModal==17?tr("Copie SD vers dossier ASM/BAS (nouveau nom)","SD copy to ASM/BAS folder (new name)"):studioModal==16?tr("Chercher nom SD / sous-dossiers","Search SD name / subfolders"):studioModal==15?tr("Copier vers un emplacement vide","Copy to an empty slot"):studioModal==10?tr("Presse-papiers","Clipboard"):studioModal==14?tr("Flash interne indisponible","Internal Flash unavailable"):studioModal==8?tr("Ouvrir un programme","Open a program"):studioModal==4?tr("Programmes en Flash (8 emplacements)","Internal programs (8 slots)"):studioModal==11?tr("Gestion Flash : choisir emplacement","Manage Flash: select slot"):studioModal==12?tr("Gestion emplacement","Manage slot"):studioModal==13?tr("Renommer emplacement","Rename slot"):studioModal==9?tr("Exemples MC68000","MC68000 examples"):studioModal==3?tr("Recherche et bibliotheque","Search and library"):studioModal==1?tr("Nouveau programme","New program"):studioModal==2?tr("Sauver dans Flash","Save to Flash"):studioModal==5?tr("Rechercher un texte","Find text"):studioModal==6?tr("Texte a remplacer","Text to replace"):tr("Remplacer par","Replacement text");
    title(24,86,name,mint);
    studioBtn(670,78,100,36,tr("Fermer","Close"));
    if(studioModal==14){
        TypeUI::bounded(24,132,746,tr("Ancienne bibliotheque Flash indisponible. Aucun formatage.","Legacy Flash library unavailable. No formatting."),amber,POLICE_18);
    }
    else if(studioModal==21){
        studioBtn(24,132,746,66,tr("Creer un dossier dans le dossier courant","Create folder in current directory"));
        studioBtn(24,214,746,66,tr("Renommer le fichier selectionne","Rename selected file"));
        studioBtn(24,296,746,66,tr("Supprimer le fichier selectionne","Delete selected file"),red);
        studioBtn(24,374,746,48,tr("Recuperer copie depuis original selectionne","Recover copy from selected original"));
        TypeUI::bounded(24,432,746,tr("STOP et confirmation requis. ROM protegees.","STOP and confirmation required. ROM protected."),amber,POLICE_16);
    }
    else if(studioModal==20){
        studioBtn(24,132,746,66,tr("Enregistrer sous microSD (nouveau fichier)","Save as microSD (new file)"));
        studioBtn(24,214,746,66,tr("Bibliotheque Flash interne (8 emplacements)","Internal Flash library (8 slots)"));
        TypeUI::bounded(24,304,746,tr("SD : aucun remplacement de fichier existant.","SD: existing files are never replaced."),amber,POLICE_18);
        TypeUI::bounded(24,340,746,tr("Flash : confirmation avant remplacement d'un emplacement.","Flash: confirmation before replacing a slot."),white,POLICE_18);
        studioBtn(24,392,746,44,tr("Annuler","Cancel"));
    }
    else if(studioModal==8){
        studioBtn(24,132,746,66,tr("Ouvrir depuis la microSD","Open from microSD"));
        studioBtn(24,214,746,66,tr("Bibliotheque Flash interne","Internal Flash library"));
        studioBtn(24,296,746,66,tr("Exemples MC68000","MC68000 examples"));
        studioBtn(24,374,746,55,tr("Nouveau programme","New program"));
    }
    else if(studioModal==3){
        const char* labels[]={
            tr("Bibliotheque Flash","Flash library"),tr("Exemples","Examples"),tr("Charger RAM","Load RAM"),tr("Annuler","Undo"),tr("Retablir","Redo"),tr("Rechercher","Find"),tr("Remplacer","Replace"),tr("Coller / Couper","Paste / Cut")
        };
        for(int i=0;i<8;i++)studioBtn(24+(i%2)*380,132+(i/2)*68,364,55,labels[i]);
        studioBtn(24,404,364,40,tr("Inserer ligne","Insert line"));
        studioBtn(404,404,364,40,tr("Supprimer ligne","Delete line"));
    }
    else if(studioModal==9){
        for(unsigned j=0;j<8;++j){
            unsigned i=academyPage10*8+j;
            if(i>=studioExampleCount)break;
            char b[100];
            snprintf(b,sizeof b,"%c%02u  %.40s",academyProgress136.passed[i]?'+':' ',i+1,studioExampleTitle(i,en));
            studioBtn(24+(j%2)*380,132+(j/2)*68,364,55,b,studioConfirm&&studioSlot==int(i)?green:blue);
        }
        studioBtn(24,407,160,40,tr("Precedent","Previous"));
        studioBtn(610,407,160,40,tr("Suivant","Next"));
        char info[100];
        snprintf(info,sizeof info,"%u / %u | OK %u/74",academyPage10+1,(studioExampleCount+7)/8,academyProgress136.count());
        studioBtn(190,407,230,40,academyBuiltin57?tr("Source : integree","Source: built-in"):tr("Source : SD","Source: SD"));
        TypeUI::bounded(428,414,174,info,mint,POLICE_18);
    }
    else if(studioModal==4||studioModal==11||studioModal==15){
        for(unsigned i=0;i<8;i++){
            char b[100];
            snprintf(b,sizeof b,"%u  %.40s",i+1,studioNames[i][0]?studioNames[i]:tr("Vide","Empty"));
            studioBtn(24+(i%2)*380,132+(i/2)*68,364,55,b,studioConfirm&&studioSlot==int(i)?green:blue);
        }
        if(studioModal==4){
            studioBtn(24,407,360,35,studioSaveMode?tr("Sauver : choisir emplacement","Save: select slot"):tr("Ouvrir : choisir emplacement","Open: select slot"));
            studioBtn(404,407,366,35,tr("Gestion des emplacements","Manage slots"));
        }
    }
    else if(studioModal==12){
        studioBtn(24,132,746,66,tr("Renommer","Rename"));
        studioBtn(24,214,746,66,studioConfirm?tr("Confirmer suppression","Confirm deletion"):tr("Supprimer","Delete"),red);
        studioBtn(24,296,746,66,tr("Copier vers emplacement vide","Copy to empty slot"));
    }
    else if(studioModal==10){
        studioBtn(24,132,746,66,tr("Coller","Paste"));
        studioBtn(24,214,746,66,tr("Couper","Cut"));
    }
    else{
        rect_arrondi(24,126,746,44,5,panel);
        TypeUI::bounded(32,136,728,studioInput,white,POLICE_18);
        studioBtn(24,180,180,46,tr("Effacer","Clear"));
        if(studioModal==7)studioBtn(212,180,236,46,tr("Tout remplacer","Replace all"));
        else{
            studioBtn(212,180,112,46,studioModal==16&&ready&&!mex_is_stopped()?"STOP":tr("Annuler","Undo"),studioModal==16&&ready&&!mex_is_stopped()?red:inputHistory43.canUndo()?blue:panel);
            studioBtn(332,180,116,46,tr("Retablir","Redo"),inputHistory43.canRedo()?blue:panel);
        }
        studioBtn(456,180,314,46,studioModal==18?tr("Enregistrer","Save"):(studioConfirm?tr("Confirmer","Confirm"):"OK"),green);
        for(int i=0;i<40;i++){
            const char* sy="1234567890!@#$%^&*()[]{}<>/=?+\\|;:\"'.,_-";
            char k[]={
                studioModalSym?sy[i]:freeKeys()[i],0
            };
            studioBtn(24+(i%10)*75,240+(i/10)*40,70,37,k);
        }
        studioBtn(24,402,145,38,"SYM");
        studioBtn(176,402,145,38,tr("Espace","Space"));
        studioBtn(328,402,145,38,tr("Effacer","Delete"));
        if(studioModal!=19&&(studioModal<21||studioModal==26))studioBtn(480,402,145,38,((studioModal==17&&selectedKind()==FileBrowser7::Basic)||((studioModal==18||studioModal==26)&&view==BASIC))?".BAS":".ASM");
    }
    if(studioModal==1&&activeDraft()&&asm32.modified()){
        studioBtn(633,402,137,38,tr("Sauver + OK","Save + OK"),green);
        TypeUI::bounded(24,448,746,tr("Sauver le brouillon avant de creer le nouveau.","Save the draft before creating the new one."),amber,POLICE_13);
    }
    if((studioModal==18||studioModal==26)){
        studioBtn(633,402,137,38,studioModal==18?tr("Dossier","Folder"):(useLastFolder26?tr("Dernier","Last"):tr("Racine","Root")));
        const char* current=view==BASIC?basicName32:(freeEditor?freeEditor->draft.name:"PROGRAM.ASM");
        char currentLabel43[120];
        snprintf(currentLabel43,sizeof currentLabel43,"%s %s: %.75s",tr("Sauver","Save"),view==BASIC?"BASIC":"ASM",current);
        rect(12,75,652,35,studioDark);
        TypeUI::bounded(24,82,638,currentLabel43,amber,POLICE_22);
        TypeUI::bounded(24,110,746,useLastFolder26?fileFolder:(studioModal==18&&saveFolder32[0]?saveFolder32:(view==BASIC?"/MEX68K/basic":"/MEX68K/asm")),mint,POLICE_13);
    }
    if(studioModal==17||studioModal==19||(studioModal>=22&&studioModal<=25))TypeUI::bounded(24,110,746,studioModal==22?fileFolder:mutationPath58,mint,POLICE_13);
}
void studioModalTap(int x,int y){
    if(studioModal==28){
        if(y>=150&&y<378&&x>=24&&x<770){
            unsigned i=unsigned(y-150)/38;
            char child[FileBrowser7::PathSize];
            if(i<saveCount36&&FileOps143::folderDestination(saveFolder32,saveRows36[i].name,child,sizeof child)){
                snprintf(saveFolder32,sizeof saveFolder32,"%s",child);
                saveSkip36=0;
                saveList36();
            }
        }
        else if(y>=384&&y<422){
            if(x<169){
                if(strcmp(saveFolder32,saveRoot36()))FileBrowser7::parent(saveFolder32);
                saveSkip36=0;
                saveList36();
            }
            else if(x<275){
                saveSkip36=saveSkip36>=6?saveSkip36-6:0;
                saveList36();
            }
            else if(x<381){
                if(saveMore36){
                    saveSkip36+=6;
                    saveList36();
                }
            }
            else if(x<770)studioModal=18;
        }
        dirty=true;
        return;
    }
    if (studioModal==27) {
        if (studioHit(x,y,670,78,100,36)) {
            studioModal=0;
            setView(DEBUG);
            return;
        }
        if (!loadedMapValid || !loadedSource33) return;
        unsigned rows=1;
        for(const char* p=loadedSource33->text;*p;++p)if(*p=='\n')++rows;
        if (studioHit(x,y,24,408,170,42)) loadedTop33=loadedTop33>8?loadedTop33-8:0;
        else if (studioHit(x,y,204,408,170,42)) loadedTop33=std::min<unsigned>(rows-1,loadedTop33+8);
        else if (studioHit(x,y,384,408,170,42)||studioHit(x,y,564,408,206,42)) {
            unsigned l=x<554?loadedPCLine33():(entryKnown?freeAddressLine(entryPC):0);
            if(l)loadedTop33=l>4?l-4:0;
            else notice(tr("Ligne non identifiee","Line unidentified"));
        }
        dirty=true;
        return;
    }
    if(studioHit(x,y,670,78,100,36)){
        studioModal=0;
        pendingOpen38=false;
        cancelDraft55();
        return;
    }
    if(studioModal==1&&activeDraft()&&asm32.modified()&&studioHit(x,y,633,402,137,38)){
        if(!StudioDraft42::nameValid(studioInput)){
            notice(tr("Nom invalide","Invalid name"));
            return;
        }
        snprintf(draftNewName55,sizeof draftNewName55,"%s",studioInput);
        draftAction55=DraftAction55::NewAsm;
        saveDialog1322(false);
        return;
    }
    if((studioModal==18||studioModal==26)&&studioHit(x,y,633,402,137,38)){
        if(studioModal==18){
            saveSkip36=0;
            saveList36();
            studioModal=28;
            dirty=true;
            return;
        }
        if(!useLastFolder26){
            char path[FileBrowser7::PathSize];
            if(!FileOps143::sourceDestination(view==BASIC,fileFolder,view==BASIC?"TEST.BAS":"TEST.ASM",path,sizeof path)){
                notice(tr("Dernier dossier incompatible avec ce type","Last folder incompatible with this type"));
                return;
            }
        }
        useLastFolder26=!useLastFolder26;
        studioConfirm=false;
        dirty=true;
        return;
    }
    if(studioModal==14){
        notice(tr("Ancienne Flash en lecture seule","Legacy Flash read only"));
        return;
    }
    if(studioModal==21){
        if(manageRevision26!=fileRevision){
            studioModal=0;
            notice(tr("Liste de fichiers perimee","Stale file list"));
            return;
        }
        if(studioHit(x,y,24,132,746,66)){
            studioDialog(22);
            return;
        }
        if(studioHit(x,y,24,214,746,66)||studioHit(x,y,24,296,746,66)||studioHit(x,y,24,374,746,48)){
            char path[FileBrowser7::PathSize];
            if(!mutationMatches58()||
            !filePath(unsigned(selected),path)||!FileOps143::mutablePath(path)){
                notice(tr("Selectionner un fichier modifiable","Select mutable file"));
                return;
            }
            studioDialog(y<280?23:y<374?24:25);
            if(studioModal==25) studioInput[0]=0;
            else snprintf(studioInput,sizeof studioInput,"%.79s",entries[selected].name);
            return;
        }
        return;
    }
    if(studioModal==20){
        if(studioHit(x,y,24,132,746,66)){
            studioDialog(18);
            snprintf(studioInput,sizeof studioInput,"EXP%08lX.ASM",(unsigned long)millis());
        }
        else if(studioHit(x,y,24,214,746,66))studioLibrary(true);
        else if(studioHit(x,y,24,392,746,44))studioModal=0;
        return;
    }
    if(studioModal==8){
        if(studioHit(x,y,24,132,746,66)){
            studioModal=0;
            setView(FILES);
            fileRoot(0);
        }
        else if(studioHit(x,y,24,214,746,66))studioLibrary(false);
        else if(studioHit(x,y,24,296,746,66))studioDialog(9);
        else if(studioHit(x,y,24,374,746,55)){
            studioDialog(1);
            strcpy(studioInput,"PROGRAM.ASM");
        }
        return;
    }
    if(studioModal==4&&studioHit(x,y,404,407,366,35)){
        studioDialog(11);
        return;
    }
    if(studioModal==12){
        if(studioHit(x,y,24,132,746,66)){
            studioDialog(13);
            snprintf(studioInput,sizeof studioInput,"%s",studioNames[studioSlot]);
        }
        else if(studioHit(x,y,24,214,746,66)){
            if(!studioConfirm){
                studioConfirm=true;
                notice(tr("Confirmer suppression emplacement","Confirm slot deletion"));
            }
            else if(studioDeleteSlot(studioSlot)){
                studioDialog(11);
                notice(tr("Emplacement supprime","Slot deleted"));
            }
            else notice(tr("Suppression Flash echouee","Flash delete failed"));
        }
        else if(studioHit(x,y,24,296,746,66))studioDialog(15);
        return;
    }
    if(studioModal==9){
        if(studioHit(x,y,190,407,230,40)){
            academyBuiltin57=!academyBuiltin57;
            studioConfirm=false;
            studioSlot=-1;
            dirty=true;
            return;
        }
        if(studioHit(x,y,24,407,160,40)||studioHit(x,y,610,407,160,40)){
            if(x<184&&academyPage10) --academyPage10;
            if(x>=610&&(academyPage10+1)*8<studioExampleCount) ++academyPage10;
            studioConfirm=false;
            studioSlot=-1;
            dirty=true;
            return;
        }
        for(unsigned j=0;j<8;++j)if(studioHit(x,y,24+(j%2)*380,132+(j/2)*68,364,55)){
            unsigned i=academyPage10*8+j;
            if(i>=studioExampleCount)return;
            if(!studioConfirm||studioSlot!=int(i)){
                studioConfirm=true;
                studioSlot=i;
                notice(tr("Retoucher exemple pour remplacer brouillon","Tap example again to replace draft"));
            }
            else if(!studioOpenExample(i,academyBuiltin57))notice(tr("Ouverture exemple refusee","Example import refused"));
            return;
        }
        return;
    }
    if(studioModal==3&&y>=404&&y<444&&x>=24&&x<768){
        if(x<388||x>=404){
            studioModal=0;
            studioLine(x>=404);
        }
        return;
    }
    if(studioModal==4||studioModal==3||studioModal==11||studioModal==15){
        for(int i=0;i<8;i++)if(studioHit(x,y,24+(i%2)*380,132+(i/2)*68,364,55)){
            if(studioModal==15){
                if(studioCopySlot(studioSlot,i)){
                    studioDialog(11);
                    notice(tr("Emplacement copie","Slot copied"));
                }
                else notice(tr("Copie refusee : destination vide requise","Copy refused: empty destination required"));
                return;
            }
            if(studioModal==11){
                if(studioNames[i][0]){
                    studioSlot=i;
                    studioDialog(12);
                }
                else notice(tr("Emplacement vide","Empty slot"));
                return;
            }
            if(studioModal==4){
                if(studioSaveMode){
                    studioSlot=i;
                    studioDialog(2);
                    snprintf(studioInput,sizeof studioInput,"%s",freeEditor->draft.name);
                }
                else if(!studioConfirm||studioSlot!=i){
                    studioSlot=i;
                    studioConfirm=true;
                    notice(tr("Retoucher pour ouvrir / remplacer brouillon","Tap again to open / replace draft"));
                }
                else if(!studioOpenSlot(i))notice(tr("Emplacement Flash vide ou invalide","Flash slot empty / invalid"));
                return;
            }
            switch(i){
                case 0:studioLibrary(false);
                break;
                case 1:studioDialog(9);
                break;
                case 2:studioModal=0;
                if(!ready||!mex_is_stopped())notice(tr("Arreter le processeur","Stop the processor"));
                else if(protectedObject52()||basicActive()){
                    if(freeBuild(false,false))requestTransition50(Transition50::AsmLoad);
                }
                else prepareAsm38(false,true);
                break;
                case 3:studioModal=0;
                freeChanged(freeEditor->undo());
                break;
                case 4:studioModal=0;
                freeChanged(freeEditor->redo());
                break;
                case 5:studioDialog(5);
                snprintf(studioInput,sizeof studioInput,"%s",studioQuery);
                break;
                case 6:studioDialog(6);
                break;
                case 7:studioDialog(10);
                break;
            }
            return;
        }
        return;
    }
    if(studioModal==10){
        if(studioHit(x,y,24,132,746,66)){
            studioModal=0;
            freeChanged(freeEditor->paste());
        }
        else if(studioHit(x,y,24,214,746,66)){
            studioModal=0;
            freeChanged(freeEditor->cut());
        }
        return;
    }
    if(y>=180&&y<226){
        if(x>=24&&x<204){
            inputHistory43.checkpoint(studioInput);
            studioInput[0]=0;
            studioConfirm=false;
            return;
        }
        if(studioModal!=7&&x>=212&&x<448){
            if(x<324&&studioModal==16&&ready&&!mex_is_stopped()){
                mex_pause();
                notice(tr("CPU arrete : lancer la recherche","CPU stopped: start search"));
                return;
            }
            if(x<324)inputHistory43.undo(studioInput);
            else if(x>=332)inputHistory43.redo(studioInput);
            studioConfirm=false;
            return;
        }
        bool all=studioModal==7&&x>=212&&x<448;
        if(!all&&(x<456||x>=770))return;
        if(studioModal==16){
            if(fileSearch1321(studioInput))studioModal=0;
        }
        else if(studioModal>=22&&studioModal<=25){
            if(manageRevision26!=fileRevision||(studioModal!=22&&!mutationMatches58())){
                studioModal=0;
                studioConfirm=false;
                notice(tr("Selection perimee","Stale selection"));
                return;
            }
            if(!sdGuard1322()){
                notice(tr("Arreter CPU ; carte SD requise","STOP / SD required"));
                return;
            }
            if(!studioConfirm){
                studioConfirm=true;
                notice(studioModal==24?tr("Confirmer suppression definitive","Confirm permanent deletion"):studioModal==25?tr("Confirmer comparaison et publication","Confirm comparison and publication"):tr("Confirmer sans ecrasement","Confirm without overwrite"));
                return;
            }
            bool ok=studioModal==22?makeFolder26(studioInput,manageRevision26):
            selected>=0&&fileAction143(unsigned(selected),studioModal==23?'r':studioModal==25?'v':'d',studioInput);
            studioModal=0;
            studioConfirm=false;
            if(!ok)dirty=true;
        }
        else if(studioModal==17||(studioModal==18||studioModal==26)||studioModal==19){
            if((studioModal==17||studioModal==19)&&!mutationMatches58()){
                studioModal=0;
                studioConfirm=false;
                notice(tr("Selection perimee","Stale selection"));
                return;
            }
            if((studioModal==17||studioModal==19)&&!sdGuard1322()){
                notice(tr("Arreter CPU ; carte SD requise","STOP / SD required"));
                return;
            }
            if(studioModal!=18&&!studioConfirm){
                studioConfirm=true;
                notice(studioModal==26?tr("Comparer brouillon et fichier en attente","Compare draft with pending file"):tr("Confirmer creation sans ecrasement","Confirm create without overwrite"));
                return;
            }
            const bool saveDraft=(studioModal==18||studioModal==26), binaryCopy=studioModal==19, recover=studioModal==26;
            studioModal=0;
            studioConfirm=false;
            if(saveDraft){
                const char* dest=useLastFolder26?fileFolder:(!recover&&saveFolder32[0]?saveFolder32:nullptr);
                if(ready&&!mex_is_stopped()&&!basicSending&&!basicWaitTutor38&&!TapeAudio9::playing){
                    mex_pause();
                    notice(tr("CPU mis en pause pour sauvegarder","CPU paused for save"));
                }
                localSave43=true;
                saveProgress43(10);
                draw();
                const bool saved43=saveDraft1322(view==BASIC,studioInput,dest,recover);
                localSave43=false;
                saveProgress43(saved43?100:101);
                if(!saved43) {
                    studioModal=recover?26:18;
                    notice(tr("Enregistrement impossible; verifier SD, nom ou transfert","Save failed; check SD, name or transfer"));
                }
                else if(!recover)finishOpen38();
            }
            else if(selected>=0){
                if(binaryCopy)fileAction143(unsigned(selected),'c',studioInput);
                else copyFile1322(unsigned(selected),studioInput);
            }
        }
        else if(studioModal==1){
            if(!studioConfirm&&freeEditor->length()&&asm32.modified()){
                studioConfirm=true;
                notice(tr("Confirmer nouveau brouillon","Confirm new draft"));
                return;
            }
            if(!StudioDraft42::nameValid(studioInput)){
                notice(tr("Nom invalide","Invalid name"));
                return;
            }
            importFree("    ORG $1400\n",studioInput);
            freeEditor->keyboard=true;
            studioModal=0;
            notice(tr("Nouvelle source ; RAM inchangee","New source | RAM unchanged"));
        }
        else if(studioModal==2){
            if(studioNames[studioSlot][0]&&!studioConfirm){
                studioConfirm=true;
                notice(tr("Confirmer remplacement emplacement Flash","Confirm overwrite Flash slot"));
                return;
            }
            if(studioSaveSlot(studioSlot,studioInput)){
                studioModal=0;
                notice(tr("Flash enregistree","Flash saved"));
            }
            else notice(tr("Flash indisponible ou sauvegarde refusee","Flash unavailable / save refused"));
        }
        else if(studioModal==13){
            if(studioRenameSlot(studioSlot,studioInput)){
                studioDialog(11);
                notice(tr("Emplacement renomme","Slot renamed"));
            }
            else notice(tr("Renommage Flash echoue","Flash rename failed"));
        }
        else if(studioModal==5){
            snprintf(studioQuery,sizeof studioQuery,"%s",studioInput);
            if(freeEditor->find(studioInput,false)){
                studioModal=0;
                freeReveal();
                notice(tr("Resultat selectionne","Match selected"));
            }
            else notice(tr("Aucun resultat","No match"));
        }
        else if(studioModal==6){
            if(!studioInput[0])return;
            strcpy(studioQuery,studioInput);
            studioDialog(7);
        }
        else if(studioModal==7){
            bool ok=all?freeEditor->replaceAll(studioQuery,studioInput,false,textBuffer):freeEditor->find(studioQuery,false)&&freeEditor->insert(studioInput);
            if(ok){
                studioModal=0;
                freeChanged(true);
            }
            else notice(tr("Aucun resultat ou capacite atteinte","No match / capacity"));
        }
        return;
    }
    char before43[80];
    strcpy(before43,studioInput);
    size_t n=strlen(studioInput);
    char c=0;
    if(x>=24&&x<774&&y>=240&&y<400&&(x-24)%75<70&&(y-240)%40<37){
        unsigned i=(y-240)/40*10+(x-24)/75;
        const char* sy="1234567890!@#$%^&*()[]{}<>/=?+\\|;:\"'.,_-";
        c=studioModalSym?sy[i]:freeKeys()[i];
    }
    else if(y>=402&&y<440){
        if(x>=24&&x<169)studioModalSym=!studioModalSym;
        else if(x>=176&&x<321)c=' ';
        else if(x>=328&&x<473&&n)studioInput[n-1]=0;
        else if(studioModal!=19&&(studioModal<21||studioModal==26)&&x>=480&&x<625&&n<=(studioModal==16?60u:75u))strcat(studioInput,((studioModal==17&&selectedKind()==FileBrowser7::Basic)||((studioModal==18||studioModal==26)&&view==BASIC))?".BAS":".ASM");
    }
    if(c&&n<(studioModal==16?64u:79u)){
        studioInput[n]=c;
        studioInput[n+1]=0;
    }
    if(strcmp(before43,studioInput)){
        inputHistory43.checkpoint(before43);
    }
    studioConfirm=false;
}
// Common editor draws both languages; the action handlers remain language-specific.
void drawFreeEditor(){
    drawUnified34(*freeEditor,false,freePCLine(),freeResult.line);
    if(studioModal)drawStudioModal();
}
void freeTap(int x,int y){
    static uint32_t confirmHash=0;
    static EditorAction34 confirmOp=EditorAction34::None;
    static uint32_t confirmAt=0;
    if(studioModal){
        studioModalTap(x,y);
        return;
    }
    auto& e=*freeEditor;
    const auto op=tapUnified34(e,false,x,y,freeChanged);
    using A=EditorAction34;
    if(op!=A::Load&&op!=A::Run&&op!=A::Debug)confirmOp=A::None;
    if(op==A::None)return;
    if(asmProfile42&&(op==A::Build||op==A::Load||op==A::Run||op==A::Debug)){
        setView(PROCESS42);
        notice(tr("Choisir le parcours historique","Choose the historical workflow"));
        return;
    }
    if(op==A::New){
        studioDialog(1);
        strcpy(studioInput,"PROGRAM.ASM");
    }
    else if(op==A::Open)openTape46(false,false);
    else if(op==A::Save)openTape46(false,true);
    else if(op==A::Examples)openEditorFiles38(false,true);
    else if(op==A::Advanced)studioDialog(3);
    else if(op==A::Build)freeBuild(false);
    else if(op==A::Load||op==A::Run||op==A::Debug){
        if(basicActive()||(protectedObject52()&&!(op==A::Debug&&asm32.matches()&&loadedMapValid&&!ramUncertain32))){
            if(freeBuild(false,false))requestTransition50(op==A::Load?Transition50::AsmLoad:op==A::Run?Transition50::AsmRun:Transition50::AsmDebug);
            return;
        }
        const bool replacing=ready&&entryKnown&&!asm32.matches();
        if(replacing||(ready&&!mex_is_stopped()&&(op==A::Run||!asm32.matches()))){
            uint32_t h=StudioStore42::checksum(e.draft.text,e.length());
            if(confirmOp!=op||confirmHash!=h||uint32_t(millis()-confirmAt)>5000u){
                confirmOp=op;
                confirmHash=h;
                confirmAt=millis();
                notice(tr("Remplacer le programme en RAM ? Retouchez pour confirmer","Replace program in RAM? Tap again to confirm"));
                return;
            }
        }
        confirmOp=A::None;
        if(op==A::Debug&&asm32.matches()&&loadedMapValid&&!ramUncertain32){
            if(!mex_is_stopped())mex_pause();
            if(runCurrent32(false))return;
            notice(tr("RAM modifiee : verifier puis executer","RAM changed: check then run"));
            return;
        }
        prepareAsm38(op==A::Run,op==A::Load);
    }
}
