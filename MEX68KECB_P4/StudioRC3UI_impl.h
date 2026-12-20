// inspired TFT workspace, using real Musashi / AsmProject state.
// Included inside P4_App's single-owner namespace.
using StudioRC3::Cell;
constexpr auto studioDark=rgb(15,31,45), muted=rgb(157,186,202), accent=rgb(68,173,205);
enum EditKind {
    EDIT_REG=0,EDIT_BYTE=1,EDIT_ADDRESS=2,EDIT_ENTRY=6,EDIT_HELP=8,EDIT_FLAGS=9,EDIT_REPLACE=11,EDIT_TRACE=12,EDIT_WATCH=13,EDIT_STACK=14,EDIT_IRQ=15,EDIT_WATCH_ADDR=16,EDIT_BP_ADDR=17,EDIT_DIS_ADDR=18,EDIT_BP_LIST=19,EDIT_DIS_DETAIL=20,EDIT_MEM_VALUE=21,EDIT_MEM_FIRST=22,EDIT_MEM_LAST=23,EDIT_MEM_FIND=24,EDIT_MEM_JUMP=25,EDIT_MEM_ASCII=26,EDIT_STEP_OUT23=27,EDIT_CLEAR_BP23=28,EDIT_COND23=29,EDIT_COND_ADDRESS23=30,EDIT_COND_VALUE23=31,EDIT_REPLAY39=32,EDIT_ASM_RUN39=33,EDIT_RETURN_TUTOR40=34,EDIT_TAPE_GUIDE461=35,EDIT_BIN_BASE52=36,EDIT_BIN_ENTRY52=37
};
static void drawTapeGuide461();
static void tapTapeGuide461(int x,int y);
unsigned condAddr23=0,condReg23=0,condCmp23=0;
uint32_t condValue23=0;
static TextHistory43<9> hexHistory43;
static TextHistory43<5> asciiHistory43;
bool editActive(){
    return editKind>=0;
}
void cellText(Cell c,const char* s,uint16_t color=white){
    rect_arrondi(c.x,c.y,c.w,c.h,4,rgb(28,92,122));
    rect_arrondi(c.x+2,c.y+2,c.w-4,c.h-4,3,studioDark);
    TypeUI::label(c.x,c.y,c.w,c.h,s,color,POLICE_18);
}
const char* regName(unsigned i,char* b){
    if(i<16){
        snprintf(b,8,"%c%u",i<8?'D':'A',i%8);
        return b;
    }
    return specialRegs[i-16];
}
void openEdit(int kind,unsigned target=0){
    hexHistory43.clear();
    asciiHistory43.clear();
    editKind=kind;
    editTarget=target;
    editDigits[0]=0;
    menu=0;
    replayConfirm=false;
    dirty=true;
}
void helpRC3(){
    openEdit(EDIT_HELP);
}
void startRegEdit(unsigned id){
    if(!ready||!mex_is_stopped()){
        notice(tr("STOP avant modification","STOP before editing"));
        return;
    }
    openEdit(EDIT_REG,id);
}
void startByteEdit(unsigned addr){
    if(!ready||!mex_is_stopped()||!mex_ram_range(addr,1)){
        notice(tr("STOP + RAM uniquement (ROM protegee)","STOP + RAM only (ROM protected)"));
        return;
    }
    openEdit(EDIT_BYTE,addr);
}
void scrollMem(int rows){
    mem=view==MEM?memExplorer.scroll(mem,rows):StudioRC3::scrollAddress(mem,rows,0xffff50u);
}
void debugMemoryJump20(unsigned a){
    mem=min(a&0xfffff0u,0xffff50u);
    dirty=true;
}
void memoryJump(unsigned a){
    a &= 0xffffffu;
    memExplorer.reveal(a);
    mem=memExplorer.clamp(a);
    if(view!=MEM&&mem>MemoryExplorer52::LastPage)mem=MemoryExplorer52::LastPage;
    memExplorer.selected=a;
    dirty=true;
}
void memoryFind(bool next){
    if(!ready||!mex_is_stopped()){
        notice(tr("STOP avant recherche","STOP before search"));
        return;
    }
    unsigned start=next&&memExplorer.match<=MemoryExplorer52::Last?memExplorer.match+1:memExplorer.first;
    unsigned hit=memExplorer.search(start,[](unsigned a){return mex_peek(a);});
    memExplorer.match=hit;
    if(hit>MemoryExplorer52::Last){
        notice(tr("Aucun resultat (RAM / ROM)","No match (RAM / ROM)"));
        return;
    }
    memoryJump(hit);
    char b[64];
    snprintf(b,sizeof b,"%s $%06X",tr("Trouve","Found"),hit);
    notice(b);
}
bool memoryWritable(unsigned a,unsigned n){
    return !basicActive() && ready && mex_is_stopped() && (n==1||n==2||n==4) &&
    a>=8 && a<0x8000 && n<=0x8000-a && memExplorer.contains(a,n) &&
    (n==1||!(a&1u)) && mex_ram_range(a,n);
}
bool memoryWrite(unsigned a,unsigned n,uint32_t v){
    if(!memoryWritable(a,n)||(n<4 && v>=(1u<<(8*n))))return false;
    for(unsigned i=0;i<n;++i)if(!mex_poke(a+i,uint8_t(v>>(8*(n-1-i)))))return false;
    forgetRam32();
    memExplorer.selected=a;
    debugCompare=false;
    dirty=true;
    return true;
}
void memorySelect(unsigned a){
    memExplorer.selected=a;
    if(memoryWritable(a,memExplorer.width))openEdit(EDIT_MEM_VALUE,a);
    else notice(tr("STOP + RAM uniquement","STOP + RAM only"));
}
void memoryCapture(){
    if(ready&&mex_is_stopped()){
        memExplorer.capture(mem,[](unsigned a){return memExplorer.contains(a)?mex_peek(a):-1;});
        notice(tr("Capture de la page","Page captured"));
    }
    else notice(tr("STOP avant capture","STOP before capture"));
}
char memAscii[5]{
};
bool memAsciiLower=false;

void captureDebugBefore(){
    beforeMemAddress=mem;
    for(unsigned i=0;i<64;i++)beforeMem[i]=mex_peek(mem+i);
    for(unsigned i=0;i<20;i++)priorRegs[i]=mex_reg(MexRegister(i));
    disFollow=true;
}
uint16_t debugButtonColor20(const char* op){
    const char* status=mex_debug_status20();
    const bool running=!mex_is_stopped();
    if(!strcmp(op,"run"))return running&&!strcmp(status,"RUN")?green:panel;
    if(!strcmp(op,"stop"))return !running?red:panel;
    if(!strcmp(op,"step"))return running&&!strcmp(status,"STEP")?green:running?panel:blue;
    if(!strcmp(op,"over"))return running&&!strcmp(status,"STEP OVER")?green:running?panel:blue;
    if(!strcmp(op,"bpPC")&&running)return panel;
    return blue;
}
void startStep(bool over){
    if(!ready||basicSending){
        notice(tr("Carte indisponible ou transfert actif","Board unavailable or transfer active"));
        return;
    }
    if(!mex_is_stopped())mex_pause();
    doubleRow=-1;
    captureDebugBefore();
    debugCompare=mex_step(over)!=0;
    if(!debugCompare)notice(tr("STEP / OVER refuse","STEP / OVER refused"));
}
void flagToggle(unsigned i){
    if(protectBasic49())return;
    if(!ready||!mex_is_stopped()){
        notice(tr("Arreter le CPU avant de modifier les flags","STOP before editing flags"));
        return;
    }
    if(i<5&&mex_set_debug_register(MEX_SR,mex_reg(MEX_SR)^(16u>>i))){
        debugCompare=false;
        notice(tr("CCR modifie","CCR OK"));
    }
    else notice(tr("Modification CCR refusee","CCR refused"));
}
void drawDumpRC3(bool dbg){
    char s[20];
    unsigned rows=dbg?4:11;
    for(unsigned row=0;row<rows;row++){
        int y=(dbg?StudioRC3::SummaryDumpY:99)+row*(dbg?StudioRC3::SummaryDumpPitch:25);
        unsigned addr=mem+row*16;
        snprintf(s,sizeof s,"%06X",addr);
        texte(12,y,s,POLICE_18,muted);
        if(row%2)rect(90,y,697,dbg?StudioRC3::SummaryDumpPitch:25,rgb(19,40,53));
        char ascii[17];
        for(unsigned col=0;col<16;col++){
            auto box=dbg?StudioRC3::debugByte(row,col):StudioRC3::memByte(row,col);
            int v=ready?mex_peek(addr+col):-1;
            snprintf(s,sizeof s,v<0?"--":"%02X",v);
            texte(box.x+box.w/2,box.y+1,s,dbg?POLICE_18:POLICE_16,v<0?muted:dbg&&debugCompare&&mex_is_stopped()&&beforeMemAddress==mem&&v!=beforeMem[row*16+col]?amber:white,255,CENTRE);
            ascii[col]=v>=32&&v<127?char(v):'.';
        }
        ascii[16]=0;
        TypeUI::bounded(630,y,158,ascii,muted,dbg?POLICE_16:POLICE_13);
    }
}
DisassemblyNav24::History disHistory24;
bool disApproximate24=false;
void scrollDis(int rows) {
    if (!ready || !mex_is_stopped() || !rows) return;
    unsigned a=disFollow ? mex_reg(MEX_PC)&0xfffffeu : disAddress;
    if (disFollow) disHistory24.clear();
    const auto decode=[](unsigned address) {
        char ins[128];
        return mex_disassemble(address,ins);
    };
    const auto peek=[](unsigned address) {
        return mex_peek(address);
    };
    bool approximate=false;
    if (rows>0) {
        for (int i=0;i<rows && a<DisassemblyNav24::Last;++i) {
            unsigned n=decode(a);
            if (n<2 || n>10 || (n&1u)) n=2;
            const unsigned next=std::min<unsigned>(DisassemblyNav24::Last,a+n);
            if (next-a==n) disHistory24.remember(a,next,peek);
            else disHistory24.clear();
            a=next;
        }
    }
    else {
        for (int i=0;i>rows && a>0;--i) {
            unsigned prev=0;
            if (disHistory24.previous(a,prev,peek) ||
            DisassemblyNav24::sourcePrevious(a,prev,decode,[](unsigned p){return freeAddressLine(p)!=0;})) {
                a=prev;
            }
            else {
                a-=2;
                approximate=true;
            }
        }
    }
    disAddress=a;
    disFollow=false;
    doubleRow=-1;
    dirty=true;
    disApproximate24=approximate;
    if (approximate) notice(tr("Recul mot : limite instruction non verifiee", "Word back: instruction boundary unverified"));
}
void debugSource(){
    unsigned l=loadedPCLine33();
    if (!l) {
        notice(tr("Source non associe au PC","No verified source for PC"));
        return;
    }
    setView(ASM);
    if(view!=ASM)return;
    if (asm32.matches()) {
        freeEditor->go(l-1,0);
        freeReveal();
    }
    else openLoadedSource33(l);
}
void debugBP(unsigned a){
    if(!ready||!mex_is_stopped()){
        notice(tr("Arreter le CPU avant le point d'arret","STOP before BP"));
        return;
    }
    int r=mex_breakpoint(a);
    notice(r<0?"Breakpoint refused":r?"Breakpoint set":"Breakpoint removed");
}
// Double tap is tied to the exact rendered address, not just row number.
void debugDisTap20(int row){
    if(row<0||row>=6||!mex_is_stopped())return;
    const unsigned address=disRows[row];
    if(doubleRow==row&&editTarget==address&&uint32_t(millis()-doubleAt)<500){
        doubleRow=-1;
        debugBP(address);
    }
    else{
        doubleRow=row;
        doubleAt=millis();
        editTarget=address;
    }
}
bool debugRunTo20(unsigned address){
    if(!ready||!mex_is_stopped())return false;
    doubleRow=-1;
    captureDebugBefore();
    bool ok=mex_run_to(address)!=0;
    debugCompare=ok;
    if(ok){
        editKind=-1;
        dirty=true;
        notice("RUN TO");
    }
    return ok;
}
const char* condOps23[]={
    "==","!=","<","<=",">",">=","<","<=",">",">="
};
void openCond23(){
    if(!ready||!mex_is_stopped()){
        notice(tr("Arreter le CPU","STOP required"));
        return;
    }
    const bool set=mex_conditional_address()!=UINT32_MAX;
    condAddr23=set?mex_conditional_address():mex_reg(MEX_PC)&0xffffffu;
    condReg23=set?mex_conditional_reg():0;
    condCmp23=set?mex_conditional_compare():0;
    condValue23=set?mex_conditional_value():0;
    openEdit(EDIT_COND23);
}
unsigned stepOutMode26=0;
bool debugStepOut23(unsigned mode=0){
    if(!ready||!mex_is_stopped())return false;
    doubleRow=-1;
    captureDebugBefore();
    debugCompare=mex_step_out26(mode)!=0;
    if(debugCompare){
        editKind=-1;
        dirty=true;
        notice(mode==0?"STEP OUT RTS":mode==1?"STEP OUT A6":"STEP OUT RTE");
    }
    return debugCompare;
}
void drawDebugCompact9(){
    if(!ready){
        title(15,70,tr("ROM requise","ROM required"),amber);
        return;
    }
    char b[180];
    snprintf(b,sizeof b,"%.36s | %s | BP %u/12",programName,mex_debug_status20(),mex_breakpoint_count());
    TypeUI::bounded(14,51,320,b,amber,TypeUI::best(b,320,24,POLICE_16));
    for(unsigned i=16;i<18;i++){
        char r[8];
        snprintf(b,sizeof b,i==MEX_SR?"%s %04X":"%s %08X",regName(i,r),mex_reg(MexRegister(i)));
        cellText(StudioRC3::reg(i),b,debugCompare&&mex_is_stopped()&&mex_reg(MexRegister(i))!=priorRegs[i]?amber:white);
    }
    for(const auto& k:StudioButtons::debugSummary)button(k.x,k.y,k.w,k.h,en?k.en:k.fr,debugButtonColor20(k.op));
    TypeUI::bounded(14,119,130,disFollow?tr("Desasm. PC","Disasm. PC"):tr("Adresse libre","Browse address"),mint,POLICE_16);
    button(145,117,100,25,"PC -> ASM");
    const char* tabs39[]={
        tr("Registres","Registers"),"Code",tr("Memoire","Memory"),tr("Synthese","Overview")
    };
    for(unsigned i=0;i<4;i++)button(250+i*133,117,129,25,tabs39[i],i==3?green:panel);
    rect_arrondi(14,142,231,177,6,studioDark);
    unsigned pc=mex_reg(MEX_PC)&0xffffffu,a=disFollow?pc:disAddress;
    for(unsigned i=0;i<StudioRC3::SummaryCodeRows;i++){
        disRows[i]=a;
        char ins[128],obj[25];
        unsigned n=mex_disassemble(a,ins);
        mex_object(a,obj);
        int y=StudioRC3::SummaryCodeY+i*StudioRC3::SummaryCodePitch;
        if(a==pc)rect(17,y-1,225,33,panel);
        else if(doubleRow==int(i)&&editTarget==a)rect(17,y-1,225,33,rgb(48,85,116));
        snprintf(b,sizeof b,"%c%c%06X  %s",a==pc?'>':' ',mex_has_breakpoint(a)?'*':' ',a,obj);
        TypeUI::bounded(18,y,186,b,a==pc?mint:amber,POLICE_13);
        unsigned line=mex_is_stopped()?freeAddressLine(a):0;
        if(line){
            snprintf(b,sizeof b,"L%u",line);
            TypeUI::bounded(204,y,39,b,mint,POLICE_13);
        }
        TypeUI::bounded(18,y+14,223,ins,a==pc?mint:white,TypeUI::best(ins,223,23,POLICE_18));
        a=(a+(n?n:2))&0xffffffu;
    }
    const char* heads[]={
        "D0-D3","D4-D7","A0-A3","A4-A7"
    };
    for(unsigned c=0;c<4;c++)TypeUI::label(250+c*134,143,132,19,heads[c],mint,POLICE_16);
    for(unsigned i=0;i<16;i++){
        char r[8];
        unsigned v=mex_reg(MexRegister(i));
        auto box=StudioRC3::reg(i);
        rect_arrondi(box.x,box.y,box.w,box.h,4,rgb(28,92,122));
        rect_arrondi(box.x+2,box.y+2,box.w-4,box.h-4,3,studioDark);
        // Full 8-digit hexadecimal values in 18 px, including AAAAAAAA / DDDDDDDD.
        const auto& labelFont=POLICE_13;
        texte(box.x+3,box.y+(box.h-hauteur(labelFont))/2,regName(i,r),labelFont,muted);
        snprintf(b,sizeof b,"%08X",v);
        const auto& valueFont=POLICE_18;
        texte(box.x+box.w-4,box.y+(box.h-hauteur(valueFont))/2,b,valueFont,
        debugCompare&&mex_is_stopped()&&v!=priorRegs[i]?amber:white,255,DROITE);
    }
    const char* flags[]={
        "X","N","Z","V","C"
    };
    unsigned sr=mex_reg(MEX_SR);
    for(unsigned i=0;i<5;i++){
        auto c=StudioRC3::flag(i);
        bool on=sr&(16u>>i);
        snprintf(b,sizeof b,"%s%u",flags[i],on);
        button(c.x,c.y,c.w,c.h,b,on?green:panel);
    }
    snprintf(b,sizeof b,"S%u T%u I%u",!!(sr&0x2000),!!(sr&0x8000),(sr>>8)&7);
    TypeUI::label(505,292,160,27,b,amber,POLICE_18);
    button(672,292,110,27,"IRQ");
    button(14,321,134,25,tr("Memoire","Memory"));
    button(152,321,85,25,"PC");
    button(241,321,85,25,"SP");
    snprintf(b,sizeof b,"DUMP %06X",mem);
    button(340,321,200,25,b);
    if(entryKnown)snprintf(b,sizeof b,"%s %06X",tr("Entree","Entry"),entryPC);
    else snprintf(b,sizeof b,"%s",tr("Entree inconnue","Unknown entry"));
    TypeUI::bounded(550,325,230,b,mint,POLICE_16);
    drawDumpRC3(true);
    for(unsigned i=18;i<20;i++){
        char r[8];
        auto c=StudioRC3::reg(i);
        snprintf(b,sizeof b,"%s %08X",regName(i,r),mex_reg(MexRegister(i)));
        TypeUI::bounded(c.x,c.y,c.w,b,debugCompare&&mex_is_stopped()&&mex_reg(MexRegister(i))!=priorRegs[i]?amber:muted,POLICE_16);
    }
    if(mex_watchpoint_hit_mode())snprintf(b,sizeof b,"WATCH %u %06X %s",mex_watchpoint_hit_slot()+1,mex_watchpoint_hit_address(),mex_watchpoint_hit_mode()==1?"READ":"WRITE");
    else if(mex_breakpoint_hit()!=UINT32_MAX)snprintf(b,sizeof b,"%s %06X",mex_conditional_hit()?"COND BP":"BP",mex_breakpoint_hit());
    else if(*mex_fault())snprintf(b,sizeof b,"%s",mex_fault());
    else if(!mex_is_stopped())snprintf(b,sizeof b,"%s",mex_debug_status20());
    else if(const auto* e=mex_step_effect();e&&e->completed)snprintf(b,sizeof b,"%s %06X",tr("Prochain PC :","Next PC:"),e->next_pc);
    else snprintf(b,sizeof b,"%s",message[0]?message:tr("Arrete","Stopped"));
    TypeUI::bounded(400,425,384,b,amber,TypeUI::best(b,384,20,POLICE_16));
    button(14,443,175,35,tr("PC au debut","PC to entry"),entryKnown?rgb(105,55,147):panel);
    button(194,443,175,35,tr("Recommencer","Restart"),entryKnown?rgb(28,95,167):panel);
    button(374,443,196,35,tr("Trace","Trace"),rgb(13,111,125));
    button(575,443,145,35,tr("Point entree","Set entry"));
    button(725,443,61,35,"Flags");
}
void drawMemoryRC3(){
    mem=memExplorer.clamp(mem);
    char b[100];
    const unsigned cols=memExplorer.columns, step=528/cols;
    const unsigned pcAddress=ready?(mex_reg(MEX_PC)&0xffffffu):MemoryExplorer52::Last+1u;
    snprintf(b,sizeof b,"%s %06X",tr("DEB","START"),memExplorer.first);
    button(8,49,115,27,b);
    snprintf(b,sizeof b,"%s %06X",tr("FIN","END"),memExplorer.last);
    button(126,49,115,27,b);
    snprintf(b,sizeof b,"%u BIT BE",memExplorer.width*8);
    button(244,49,100,27,b);
    button(347,49,105,27,tr("Capture","Capture"),memExplorer.captured?green:blue);
    button(455,49,105,27,tr("HEX","HEX"));
    button(563,49,105,27,"ASCII");
    button(671,49,121,27,tr("Suivant","Next find"));
    snprintf(b,sizeof b,"%06Xh",mem);
    button(14,79,132,44,b);
    button(154,79,100,44,"PC");
    button(262,79,100,44,"SP");
    button(370,79,100,44,"ROM");
    button(478,79,100,44,"RAM");
    snprintf(b,sizeof b,"%u B / %s",cols,tr("ligne","row"));
    button(586,79,200,44,b);
    rect_arrondi(14,130,772,288,6,studioDark);
    for(unsigned row=0;row<MemoryExplorer52::State::Rows;++row){
        int y=134+int(row)*31;
        unsigned addr=mem+row*cols;
        snprintf(b,sizeof b,"%06X",addr);
        texte(20,y,b,POLICE_18,amber);
        if(row%2)rect(94,y,680,29,rgb(19,40,53));
        int values[16];
        char ascii[17];
        for(unsigned col=0;col<cols;++col){
            unsigned a=addr+col;
            int v=ready&&memExplorer.contains(a)?mex_peek(a):-1;
            values[col]=v;
            ascii[col]=v>=32&&v<127?char(v):'.';
        }
        ascii[cols]=0;
        for(unsigned col=0;col<cols;col+=memExplorer.width){
            unsigned a=addr+col;
            uint32_t val=0;
            bool valid=true,changed=false,found=false;
            for(unsigned j=0;j<memExplorer.width;++j){
                int v=values[col+j];
                if(v<0)valid=false;
                else val=(val<<8)|unsigned(v);
                changed|=memExplorer.changed(a+j,v);
                found|=memExplorer.match<=MemoryExplorer52::Last&&a+j>=memExplorer.match&&a+j-memExplorer.match<memExplorer.patternBytes;
            }
            if(valid)snprintf(b,sizeof b,"%0*X",int(memExplorer.width*2),unsigned(val));
            else snprintf(b,sizeof b,"%s",memExplorer.width==1?"--":memExplorer.width==2?"----":"--------");
            int x=100+int(col*step),w=int(memExplorer.width*step);
            bool selected=memExplorer.selected>=a&&memExplorer.selected-a<memExplorer.width;
            if(selected||found)rect(x,y,w-1,29,selected?blue:rgb(31,95,72));
            bool pc=ready&&pcAddress>=a&&pcAddress-a<memExplorer.width;
            TypeUI::label(x,y,w,29,b,!valid?muted:changed?amber:found||pc?mint:white,cols==8?POLICE_22:POLICE_18);
        }
        TypeUI::bounded(635,y,151,ascii,muted,cols==8?POLICE_18:POLICE_13);
    }
    unsigned sel=memExplorer.selected<=MemoryExplorer52::Last?memExplorer.selected:mem;
    snprintf(b,sizeof b,"%06X %s | %s",sel,MemoryExplorer52::region(sel),!ready?"ROM?":mex_is_stopped()?"STOP":"RUN");
    TypeUI::bounded(12,426,275,b,mint,POLICE_16);
    button(292,420,65,28,"- PAGE");
    button(361,420,65,28,"+ PAGE");
    button(430,420,91,28,tr("Zones","Regions"));
    button(525,420,136,28,ready&&!mex_is_stopped()?"STOP":tr("Modifier RAM","Edit RAM"),ready&&!mex_is_stopped()?red:blue);
    button(665,420,127,28,"DEBUG");
}
#include "DebugTools5_impl.h"
void drawEditRC3(){
    if(view==DEBUG)rect(0,75,800,375,studioDark);
    else rect_arrondi(12,75,776,367,8,studioDark);
    char b[150];
    button(669,80,106,38,tr("Fermer","Close"));
    if(editKind==EDIT_RETURN_TUTOR40){
        drawTutorTransition47();
        return;
    }
    if(editKind==EDIT_REPLAY39){
        title(28,92,tr("Recommencer le programme ?","Restart the program?"),mint);
        TypeUI::bounded(28,153,744,tr("La RAM et les registres seront restaures.","RAM and registers will be restored."),white,POLICE_22);
        TypeUI::bounded(28,192,744,tr("Le processeur restera arrete au debut.","CPU will stop at the entry point."),white,POLICE_22);
        button(25,285,365,65,tr("Recommencer","Restart"),green);
        button(405,285,365,65,tr("Annuler","Cancel"));
        return;
    }
    if(drawDebugTools())return;
    if(editKind==EDIT_MEM_JUMP){
        title(28,88,tr("Aller a une zone / registre","Jump to region / register"),mint);
        const char* labels[]={
            "RAM $1400","VECTORS $0","ROM $8000","I/O $10000","PC","USP","SSP","A0","A1","A2","A3","A4","A5","A6","A7","FULL RANGE"
        };
        for(int i=0;i<16;++i)button(20+(i%4)*192,140+(i/4)*63,185,54,labels[i]);
        button(20,399,360,36,tr("Effacer capture","Clear snapshot"));
        return;
    }
    if(editKind==EDIT_MEM_ASCII){
        title(28,88,tr("Recherche ASCII (1-4 caracteres)","ASCII search (1-4 characters)"),mint);
        snprintf(b,sizeof b,"%s_",memAscii);
        TypeUI::label(220,125,360,40,b,white,POLICE_30);
        button(18,125,160,40,"Undo");
        button(608,125,160,40,"Redo");
        const char* chars="1234567890QWERTYUIOPASDFGHJKL ZXCVBNM.,-";
        for(int i=0;i<40;++i){
            char k[]={
                chars[i],0
            };
            if(memAsciiLower&&k[0]>='A'&&k[0]<='Z')k[0]+=32;
            button(12+(i%10)*78,180+(i/10)*43,75,39,k[0]==' '?"SPACE":k);
        }
        button(15,370,180,48,memAsciiLower?"ABC":"abc");
        button(210,370,180,48,tr("Effacer","Clear"));
        button(405,370,180,48,"OK",green);
        button(600,370,180,48,tr("Annuler","Cancel"));
        return;
    }
    if(editKind==EDIT_TAPE_GUIDE461){
        drawTapeGuide461();
        return;
    }
    if(editKind==EDIT_HELP){
        title(28,88,tr("Aide contextuelle","Contextual help"),mint);
        const char* lines[5]={
        };
        if(view==DEBUG){
            lines[0]="RUN / STOP / STEP / OVER";
            lines[1]=tr("Double-tap sur une instruction : point d'arret.","Double tap instruction: breakpoint.");
            lines[2]=tr("STOP puis toucher registre, flag ou octet RAM.","STOP then tap register, flag or RAM byte.");
            lines[3]=tr("Rejouer restaure l'instantane du programme charge.","Replay restores the loaded program snapshot.");
            lines[4]=tr("PC origine deplace seulement le PC.","Entry PC only changes PC.");
        }
        else if(view==MEM){
            lines[0]=tr("Adresse, PC, SP, ROM, RAM : acces direct.","Address, PC, SP, ROM, RAM: direct access.");
            lines[1]=tr("8/16 octets par ligne ; largeur 8/16/32 bits BE.","8/16 bytes per row; 8/16/32-bit BE groups.");
            lines[2]=tr("STOP puis toucher une valeur RAM pour modifier.","STOP then tap a RAM value to edit.");
            lines[3]=tr("Capture : comparer ; HEX/ASCII : recherche.","Capture: compare; HEX/ASCII: find.");
            lines[4]=tr("Zones : registres ; glisser verticalement ou PAGE.","Regions: registers; swipe vertically or PAGE.");
        }
        else if(view==ASM&&freeMode){
            lines[0]=tr("Clavier / Masquer : bouton dans la barre.","Keyboard / Hide: use the toolbar button.");
            lines[1]=tr("Select. puis deplacer ; menu Recherche pour Coller.","Select then move; Search menu for Paste.");
            lines[2]=tr("8192 octets ASCII; ORG, EQU, DC, DS, instructions.","8192 ASCII bytes; ORG, EQU, DC, DS, instructions.");
            lines[3]=tr("Verifier : RAM intacte. Executer prepare et lance.","Check leaves RAM unchanged. Run prepares and starts.");
            lines[4]=tr("Macros / INCLUDE désactivées. SD : nouveau fichier.","Macros / INCLUDE disabled. SD: new file only.");
        }
        else if(view==FILES){
            lines[0]=tr("Dossiers, retour parent, recherche et menu Actions.","Folders, parent, search and Actions menu.");
            lines[1]=tr("Double appui : ouvrir; confirmation si modifications.","Double tap: open; confirm unsaved changes.");
            lines[2]=tr("Tri par nom; glisser verticalement pour parcourir.","Sort by name; swipe vertically to browse.");
            lines[3]=tr("Copier source : ASM/BAS, nouveau nom uniquement.","Copy source: ASM/BAS, new name only.");
            lines[4]=tr("STOP CPU et audio avant écriture. Jamais de formatage.","STOP CPU and audio before writing. Never format.");
        }
        else if(view==BASIC){
            lines[0]=tr("Clavier / Masquer : bouton dans la barre.","Keyboard / Hide: use the toolbar button.");
            lines[1]=tr("Sauver : enregistrer la source sur SD.","Save: store the source on SD.");
            lines[2]=tr("Executer : demarrage BASIC et transfert automatiques.","Run: automatic BASIC startup and transfer.");
            lines[3]=tr("RUN seulement apres verification LIST reussie.","RUN only after successful LIST verification.");
            lines[4]=tr("WHAT : contrôler la syntaxe dans le vrai Tiny BASIC.","WHAT: check syntax in the real Tiny BASIC.");
        }
        else if(view==TAPE){
            lines[0]=tr("Choisir une K7 (1–8), face A/B ou anciennes archives.","Choose a tape (1–8), side A/B or legacy archives.");
            lines[1]=tr("REC / PLAY : toucher deux fois pour confirmer.","REC / PLAY: touch twice to confirm.");
            lines[2]=tr("BASIC, ASM, S19 ; curseur de volume et STOP.","BASIC, ASM, S19; volume slider and STOP.");
            lines[3]=tr("STOP CPU et audio pour les opérations K7.","STOP CPU and audio for tape operations.");
            lines[4]=tr("Signal simule : protocole PORT 4 non emule.","Simulated signal: PORT 4 not emulated.");
        }
        else if(view==TERM){
            lines[0]=tr("RESET TUTOR démarre le moniteur si ROM disponible.","RESET TUTOR starts monitor if ROM available.");
            lines[1]=tr("Saisir une commande, puis ENTER pour l'envoyer.","Type a command, then ENTER to send it.");
            lines[2]=tr("HIST −/+ : parcourir les commandes précédentes.","HIST −/+: browse previous commands.");
            lines[3]=tr("Aide TUTOR : prépare la saisie, sans transmission.","TUTOR help: prepares input without transmitting.");
            lines[4]=tr("ABORT : interrompre ; MODE BASIC : changer de mode.","ABORT: interrupt; BASIC MODE: change mode.");
        }
        else if(view==DIAG){
            lines[0]=tr("Comparer Flash configurée et physique : 16 Mio.","Compare configured and physical Flash: 16 MiB.");
            lines[1]=tr("PPA/CPU, DMA et erreurs LCD : noter les compteurs.","PPA/CPU, DMA and LCD errors: record counters.");
            lines[2]=tr("CALIBRATE : étalonner les cinq cibles tactiles.","CALIBRATE: calibrate five touch targets.");
            lines[3]=tr("Wi-Fi : modification appliquée au redémarrage.","Wi-Fi: changes apply after restart.");
            lines[4]=tr("Programmes sauvegardes uniquement sur SD.","Programs saved on SD only.");
        }
        else{
            lines[0]=tr("Menu gauche : actions contextuelles.","Left menu: contextual actions.");
            lines[1]=tr("Menu droit : navigation generale.","Right menu: global navigation.");
            lines[2]=tr("Glisser du bord pour ouvrir un menu.","Swipe from edge to open menu.");
            lines[3]=tr("SD : export explicite, jamais de formatage.","SD: explicit export, never format.");
            lines[4]=tr("Terminal TUTOR reel; clavier escamotable.","Real TUTOR terminal; hideable keyboard.");
        }
        for(int i=0;i<5;i++)TypeUI::label(18,124+i*43,764,38,lines[i],white,POLICE_18);
        button(18,351,375,70,tr("Processus ASM","Assembly workflow"));
        button(405,351,375,70,tr("Processus sauvegarde K7","Tape save workflow"));
        return;
    }
    if(editKind==EDIT_FLAGS){
        title(28,89,"SR / CCR",mint);
        unsigned sr=mex_reg(MEX_SR);
        const char* fr[]={
            "X : extension","N : negatif","Z : zero","V : debordement","C : retenue"
        };
        const char* eng[]={
            "X : extend","N : negative","Z : zero","V : overflow","C : carry"
        };
        for(unsigned i=0;i<5;i++){
            snprintf(b,sizeof b,"%s = %u",en?eng[i]:fr[i],!!(sr&(16u>>i)));
            button(25+(i%2)*380,137+(i/2)*62,365,54,b,sr&(16u>>i)?green:panel);
        }
        snprintf(b,sizeof b,"S %u | %s",!!(sr&0x2000),sr&0x2000?"SUP":"USR");
        button(405,261,365,54,b,sr&0x2000?green:panel);
        snprintf(b,sizeof b,"T %u",!!(sr&0x8000));
        button(25,329,175,42,b,sr&0x8000?green:panel);
        snprintf(b,sizeof b,"IPL %u",(sr>>8)&7);
        button(210,329,175,42,b);
        button(405,329,365,42,"IRQ / Exceptions");
        button(25,382,365,44,"SR HEX");
        button(405,382,365,44,"STOP",red);
        return;
    }
    if(editKind==EDIT_REPLACE){
        if(selectedKind()==FileBrowser7::S19){
            title(28,90,tr("Charger S19 en RAM et arreter CPU ?","Load S19 into RAM and stop CPU?"),amber);
            button(25,165,365,60,tr("Confirmer","Confirm"),red);
            button(405,165,365,60,tr("Annuler","Cancel"));
        }
        else{
            title(28,90,tr("Modifications non enregistrees","Unsaved changes"),amber);
            TypeUI::bounded(28,135,740,tr("Enregistrer le programme avant d'en ouvrir un autre ?","Save this program before opening another?"),white,POLICE_22);
            button(25,190,235,65,tr("Sauver","Save"),green);
            button(273,190,250,65,tr("Ne pas sauver","Discard"),red);
            button(536,190,235,65,tr("Annuler","Cancel"));
        }
        return;
    }
    if(editKind==EDIT_REG){
        char r[8];
        snprintf(b,sizeof b,"%s = %08lX",regName(editTarget,r),(unsigned long)mex_reg(MexRegister(editTarget)));
    }
    else if(editKind==EDIT_BYTE)snprintf(b,sizeof b,"RAM %06X = %02X",editTarget,mex_peek(editTarget));
    else if(editKind==EDIT_MEM_VALUE){
        uint32_t old=0;
        for(unsigned i=0;i<memExplorer.width;++i)old=(old<<8)|unsigned(mex_peek(editTarget+i)&255);
        snprintf(b,sizeof b,"RAM %06X = %0*X (%u BIT BE)",editTarget,int(memExplorer.width*2),unsigned(old),memExplorer.width*8);
    }
    else if(editKind==EDIT_MEM_FIRST)snprintf(b,sizeof b,"%s %06X",tr("Debut plage","Range start"),memExplorer.first);
    else if(editKind==EDIT_MEM_LAST)snprintf(b,sizeof b,"%s %06X",tr("Fin plage inclusive","Inclusive end"),memExplorer.last);
    else if(editKind==EDIT_MEM_FIND)snprintf(b,sizeof b,"%s %u BIT BE",tr("Recherche HEX","HEX search"),memExplorer.width*8);
    else snprintf(b,sizeof b,"%s",editKind==EDIT_BIN_BASE52?tr("BIN : adresse de chargement HEX","BIN: load address HEX"):editKind==EDIT_BIN_ENTRY52?tr("BIN : point entree HEX - OK charge a STOP","BIN: entry HEX - OK loads at STOP"):editKind==EDIT_ENTRY?"Entry PC HEX (OK captures RAM + registers)":editKind==EDIT_WATCH_ADDR?"Watch address HEX":editKind==EDIT_BP_ADDR?"Breakpoint address HEX":editKind==EDIT_DIS_ADDR?"Disassembly address HEX":editKind==EDIT_COND_ADDRESS23?"Conditional BP address HEX":editKind==EDIT_COND_VALUE23?"Conditional BP value HEX":"Adresse HEX / Address");
    title(28,91,b,mint);
    snprintf(b,sizeof b,"%s_",editDigits);
    rect_arrondi(290,126,380,46,6,panel);
    TypeUI::label(290,126,380,46,b,white,POLICE_30);
    button(24,126,126,46,tr("Annuler","Undo"),hexHistory43.canUndo()?blue:panel);
    button(156,126,128,46,tr("Retablir","Redo"),hexHistory43.canRedo()?blue:panel);
    for(int i=0;i<16;i++){
        char k[]={
            "0123456789ABCDEF"[i],0
        };
        button(130+i%4*135,181+i/4*48,128,44,k);
    }
    button(130,382,170,45,tr("Effacer","Clear"));
    button(310,382,170,45,"OK",green);
    button(490,382,170,45,tr("Annuler","Cancel"));
}
unsigned editLimit(){
    switch(editKind){
        case EDIT_BIN_BASE52:case EDIT_BIN_ENTRY52:return 4;
        case EDIT_REG:return editTarget==MEX_SR?4:8;
        case EDIT_BYTE:return 2;
        case EDIT_MEM_VALUE:case EDIT_MEM_FIND:return memExplorer.width*2;
        case EDIT_MEM_FIRST:case EDIT_MEM_LAST:case EDIT_ADDRESS:case EDIT_ENTRY:case EDIT_WATCH_ADDR:case EDIT_BP_ADDR:case EDIT_DIS_ADDR:case EDIT_COND_ADDRESS23:return 6;
        default:return 8;
    }
}
void editTapRC3(int x,int y){
    if(editKind==EDIT_RETURN_TUTOR40){
        tapTutorTransition47(x,y);
        return;
    }
    if(x>=669&&y>=80&&y<118){
        editKind=-1;
        return;
    }
    if(editKind==EDIT_TAPE_GUIDE461){
        tapTapeGuide461(x,y);
        return;
    }
    if(editKind==EDIT_HELP){
        if(y>=351&&y<421){
            if(x>=18&&x<393){
                editKind=-1;
                setView(PROCESS42);
            }
            else if(x>=405&&x<780)editKind=EDIT_TAPE_GUIDE461;
        }
        return;
    }
    if(editKind==EDIT_REPLAY39){
        if(y>=285&&y<350){
            editKind=-1;
            if(x>=25&&x<390){
                if(ready&&entryKnown&&mex_entry_available()){
                    if(basicActive())requestTransition50(Transition50::Replay);
                    else notice(replayEntry15()?tr("Programme restaure - arrete","Program restored - stopped"):tr("Restauration impossible","Restore unavailable"));
                }
                else notice(tr("Arret et point entree requis","Stopped CPU and entry required"));
            }
        }
        return;
    }
    if(tapDebugTools(x,y))return;
    if(editKind==EDIT_MEM_JUMP){
        if(x>=20&&x<380&&y>=399&&y<435){
            memExplorer.captured=false;
            editKind=-1;
            notice(tr("Capture effacee","Snapshot cleared"));
            return;
        }
        if(x<20||x>=788||y<140||y>=392||(y-140)%63>=54||(x-20)%192>=185)return;
        int i=(y-140)/63*4+(x-20)/192;
        unsigned a=0;
        if(i<4){
            const unsigned regions[]={
                0x1400,0,0x8000,0x10000
            };
            a=regions[i];
        }
        else if(i==15){
            memExplorer.range(0,MemoryExplorer52::Last);
            a=mem;
        }
        else if(!ready)return;
        else a=mex_reg(i==4?MEX_PC:i==5?MEX_USP:i==6?MEX_SSP:MexRegister(MEX_A0+i-7));
        memoryJump(a);
        editKind=-1;
        return;
    }
    if(editKind==EDIT_MEM_ASCII){
        if(y>=125&&y<165){
            if(x<178)asciiHistory43.undo(memAscii);
            else if(x>=608)asciiHistory43.redo(memAscii);
            return;
        }
        if(x>=12&&x<792&&y>=180&&y<352&&(x-12)%78<75&&(y-180)%43<39){
            const char* chars="1234567890QWERTYUIOPASDFGHJKL ZXCVBNM.,-";
            size_t n=strlen(memAscii);
            if(n<4){
                asciiHistory43.checkpoint(memAscii);
                char c=chars[(y-180)/43*10+(x-12)/78];
                if(memAsciiLower&&c>='A'&&c<='Z')c+=32;
                memAscii[n]=c;
                memAscii[n+1]=0;
            }
            return;
        }
        if(y>=370&&y<418){
            if(x<200)memAsciiLower=!memAsciiLower;
            else if(x<400){
                asciiHistory43.checkpoint(memAscii);
                memAscii[0]=0;
            }
            else if(x<595){
                unsigned n=strlen(memAscii);
                if(n){
                    uint32_t v=0;
                    for(unsigned i=0;i<n;++i)v=(v<<8)|uint8_t(memAscii[i]);
                    memExplorer.setPattern(v,n);
                    editKind=-1;
                    memoryFind(false);
                }
            }
            else editKind=-1;
        }
        return;
    }
    if(editKind==EDIT_FLAGS){
        if(protectBasic49()){
            editKind=-1;
            return;
        }
        if(y>=137&&y<323&&x>=25&&x<770){
            unsigned i=(y-137)/62*2+(x>=405);
            if((y-137)%62>=54)return;
            if(i<5)flagToggle(i);
            else if(mex_is_stopped()&&mex_set_debug_register(MEX_SR,mex_reg(MEX_SR)^0x2000u))debugCompare=false;
            else notice(tr("Arreter le CPU","STOP required"));
        }
        else if(y>=329&&y<371){
            if(x>=405)editKind=EDIT_IRQ;
            else if(mex_is_stopped()){
                unsigned sr=mex_reg(MEX_SR);
                unsigned v=x<200?sr^0x8000u:(sr&~0x700u)|((((sr>>8)+1)&7)<<8);
                if(mex_set_debug_register(MEX_SR,v))debugCompare=false;
            }
            else notice(tr("Arreter le CPU","STOP required"));
        }
        else if(y>=382&&y<427){
            if(x<390)startRegEdit(MEX_SR);
            else if(ready)mex_pause();
        }
        return;
    }
    if(editKind==EDIT_REPLACE){
        if(view!=FILES||!SafeSD::mounted||replaceFileRevision56!=fileRevision||
        replaceIndex56!=selected||selected<0||unsigned(selected)>=entryCount||
        replaceAsmRevision56!=asm32.revision||replaceBasicRevision56!=basicRevision56()){
            editKind=-1;
            notice(tr("Selection ou brouillon modifie : rouvrir le fichier","Selection or draft changed: reopen file"));
            return;
        }
        if(selectedKind()==FileBrowser7::S19){
            if(y>=165&&y<225){
                editKind=-1;
                if(x<390)openSelected(true);
            }
            return;
        }
        if(y>=190&&y<255){
            editKind=-1;
            if(x<260)saveBeforeOpen38();
            else if(x>=273&&x<523)openSelected(true);
        }
        return;
    }
    if(y>=126&&y<172&&x>=24&&x<284){
        if(x<150)hexHistory43.undo(editDigits);
        else if(x>=156)hexHistory43.redo(editDigits);
        return;
    }
    if(x>=130&&x<670&&y>=181&&y<373&&(x-130)%135<128&&(y-181)%48<44){
        size_t n=strlen(editDigits);
        if(n<editLimit()){
            hexHistory43.checkpoint(editDigits);
            editDigits[n]="0123456789ABCDEF"[(y-181)/48*4+(x-130)/135];
            editDigits[n+1]=0;
        }
        return;
    }
    if(y<382||y>=427)return;
    if(x>=490){
        editKind=-1;
        return;
    }
    if(x<300){
        hexHistory43.checkpoint(editDigits);
        editDigits[0]=0;
        return;
    }
    uint32_t v;
    if(!StudioRC3::parseHex(editDigits,editLimit(),v))return;
    bool ok=false;
    if(editKind==EDIT_BIN_BASE52){
        if(!binSelection57()){
            notice(tr("Selection BIN modifiee : annuler et rouvrir","BIN selection changed: cancel and reopen"));
            return;
        }
        if(v<MEX_ASM_BASE||v>=0x8000u||selected<0||unsigned(selected)>=entryCount||entries[selected].bytes>0x8000u-v){
            notice(tr("Plage BIN invalide","Invalid BIN range"));
            return;
        }
        binBase52=v;
        openEdit(EDIT_BIN_ENTRY52);
        return;
    }
    if(editKind==EDIT_BIN_ENTRY52){
        if(!loadBinTft52(binBase52,v)){
            notice(tr("BIN refuse : adresse, SD ou contexte","BIN refused: address, SD or context"));
            return;
        }
        if(!transitionPending50)editKind=-1;
        return;
    }
    if((editKind==EDIT_REG||editKind==EDIT_BYTE||editKind==EDIT_ENTRY||editKind==EDIT_MEM_VALUE)&&protectBasic49()){
        editKind=-1;
        return;
    }
    switch(editKind){
        case EDIT_REG:ok=ready&&mex_is_stopped()&&mex_set_debug_register(MexRegister(editTarget),v);
        debugCompare=false;
        break;
        case EDIT_BYTE:ok=ready&&mex_is_stopped()&&mex_poke(editTarget,uint8_t(v));
        if(ok){
            forgetRam32();
            debugCompare=false;
        }
        break;
        case EDIT_ADDRESS:if(view==DEBUG)debugMemoryJump20(v);
        else memoryJump(v);
        ok=true;
        break;
        case EDIT_MEM_FIRST:ok=memExplorer.range(v,memExplorer.last);
        if(ok)mem=memExplorer.clamp(v);
        break;
        case EDIT_MEM_LAST:ok=memExplorer.range(memExplorer.first,v);
        if(ok)mem=memExplorer.clamp(mem);
        break;
        case EDIT_MEM_FIND:memExplorer.setPattern(v,memExplorer.width);
        editKind=-1;
        memoryFind(false);
        return;
        case EDIT_MEM_VALUE:ok=memoryWrite(editTarget,memExplorer.width,v);
        break;
        case EDIT_ENTRY:if(ready&&mex_is_stopped()&&(ok=mex_capture_entry_at(v))){
            entryKnown=true;
            entryAsmMap41=loadedMapValid;
            entryPC=v;
            disFollow=true;
        }
        break;
        case EDIT_WATCH_ADDR:if(ready&&mex_is_stopped()&&(ok=mex_watchpoint_set_range27(watchSlot,v,mex_watchpoint_slot_mode(watchSlot)?mex_watchpoint_slot_mode(watchSlot):MEX_WATCH_WRITE,mex_watchpoint_width27(watchSlot)))){
            editKind=EDIT_WATCH;
            notice(tr("Surveillance active","Watch OK"));
            return;
        }
        break;
        case EDIT_BP_ADDR:if(ready&&mex_is_stopped()&&(ok=mex_breakpoint_set(v,1)>=0)){
            editKind=EDIT_BP_LIST;
            notice("BP OK");
            return;
        }
        break;
        case EDIT_COND_ADDRESS23:if(!(v&1u)){
            condAddr23=v;
            openEdit(EDIT_COND23);
            return;
        }
        break;
        case EDIT_COND_VALUE23:condValue23=v;
        openEdit(EDIT_COND23);
        return;
        case EDIT_DIS_ADDR:if(!(v&1u)){
            disHistory24.clear();
            disApproximate24=false;
            disAddress=v;
            disFollow=false;
            ok=true;
        }
        break;
        default:break;
    }
    if(ok){
        editKind=-1;
        notice("OK");
    }
    else notice(tr("Valeur refusee / STOP / ROM","Value refused / STOP / ROM"));
}
void debugTapCompact9(int x,int y,bool summary=false){
    if(!ready)return;
    if(const auto* k=StudioButtons::hit(true,false,x,y,summary)){
        replayConfirm=false;
        if(!strcmp(k->op,"editor"))setView(ASM);
        else if(!strcmp(k->op,"run")){
            doubleRow=-1;
            if(mex_is_stopped()){
                captureDebugBefore();
                debugCompare=mex_resume();
                if(!debugCompare)notice(tr("Execution refusee","RUN refused"));
            }
        }
        else if(!strcmp(k->op,"stop")){
            doubleRow=-1;
            disFollow=true;
            mex_pause();
        }
        else if(!strcmp(k->op,"step"))startStep(false);
        else if(!strcmp(k->op,"over"))startStep(true);
        else if(!strcmp(k->op,"bpPC"))debugBP(mex_reg(MEX_PC));
        return;
    }
    if(y>=443&&y<478){
        if(x>=14&&x<189){
            replayConfirm=false;
            if(!protectBasic49()&&mex_is_stopped()&&entryKnown&&mex_set_debug_register(MEX_PC,entryPC)){
                disFollow=true;
                debugCompare=false;
                notice(tr("PC au debut - RAM inchangee","PC at entry - RAM unchanged"));
            }
            else notice(tr("Arret et point entree requis","Stopped CPU and entry required"));
        }
        else if(x>=194&&x<369){
            if(!entryKnown||!mex_entry_available()){
                notice(tr("Aucun etat initial disponible","No initial snapshot available"));
                return;
            }
            if(basicActive()||protectedObject52())requestTransition50(Transition50::Replay);
            else openEdit(EDIT_REPLAY39);
        }
        else if(x>=374&&x<570){
            tracePage=0;
            openEdit(EDIT_TRACE);
        }
        else if(x>=575&&x<720){
            if(mex_is_stopped())openEdit(EDIT_ENTRY);
            else notice(tr("Arreter le CPU","STOP required"));
        }
        else if(x>=725&&x<786)openEdit(EDIT_FLAGS);
        return;
    }
    replayConfirm=false;
    int id=StudioRC3::hitReg(x,y);
    if(id>=0){
        startRegEdit(unsigned(id));
        return;
    }
    if(y>=117&&y<142&&x>=145&&x<245){
        debugSource();
        return;
    }
    if(y>=117&&y<142&&x>=14&&x<145){
        if(disFollow)openEdit(EDIT_DIS_ADDR);
        else{
            disFollow=true;
            doubleRow=-1;
        }
        return;
    }
    if(y>=117&&y<142&&x>=250){
        openEdit(EDIT_FLAGS);
        return;
    }
    for(unsigned i=0;i<5;i++)if(StudioRC3::flag(i).hit(x,y)){
        flagToggle(i);
        return;
    }
    if(x>=672&&y>=292&&y<319){
        openEdit(EDIT_IRQ);
        return;
    }
    if(x>=14&&x<StudioRC3::SummaryCodeRight&&y>=StudioRC3::SummaryCodeY&&y<StudioRC3::SummaryCodeEnd&&mex_is_stopped()){
        int i=(y-StudioRC3::SummaryCodeY)/StudioRC3::SummaryCodePitch;
        debugDisTap20(i);
        return;
    }
    if(y>=321&&y<346){
        if(x>=14&&x<148)setView(MEM);
        else if(x>=152&&x<237){
            debugMemoryJump20(mex_reg(MEX_PC));
            disFollow=true;
        }
        else if(x>=241&&x<326)debugMemoryJump20(mex_reg(MEX_A7));
        else if(x>=340&&x<540)openEdit(EDIT_ADDRESS);
        mem=min(mem,0xffff50u);
        return;
    }
    int b=StudioRC3::hitByte(x,y,true);
    if(b>=0)startByteEdit(mem+unsigned(b));
}
void memoryTapRC3(int x,int y){
    if(y>=49&&y<76){
        if(x<124)openEdit(EDIT_MEM_FIRST);
        else if(x<243)openEdit(EDIT_MEM_LAST);
        else if(x<346)memExplorer.nextWidth();
        else if(x<454)memoryCapture();
        else if(x<562)openEdit(EDIT_MEM_FIND);
        else if(x<670){
            memAscii[0]=0;
            memAsciiLower=false;
            openEdit(EDIT_MEM_ASCII);
        }
        else memoryFind(true);
        return;
    }
    if(y>=79&&y<123){
        if(x<150)openEdit(EDIT_ADDRESS);
        else if(x<258){
            if(ready)memoryJump(mex_reg(MEX_PC));
        }
        else if(x<366){
            if(ready)memoryJump(mex_reg(MEX_A7));
        }
        else if(x<474)memoryJump(0x8000);
        else if(x<582)memoryJump(0x1400);
        else {
            memExplorer.setColumns(memExplorer.columns==16?8:16);
            mem=memExplorer.clamp(mem);
        }
        return;
    }
    int b=memExplorer.hit(x,y);
    if(b>=0){
        unsigned n=memExplorer.width;
        memorySelect(mem+(unsigned(b)/n)*n);
        return;
    }
    if(y>=420&&y<448){
        if(x>=292&&x<359)scrollMem(-int(MemoryExplorer52::State::Rows));
        else if(x>=361&&x<428)scrollMem(MemoryExplorer52::State::Rows);
        else if(x>=430&&x<523)openEdit(EDIT_MEM_JUMP);
        else if(x>=525&&x<663){
            if(ready&&!mex_is_stopped()){
                mex_pause();
                notice(tr("CPU arrete","CPU STOP"));
                return;
            }
            unsigned a=memExplorer.selected<=MemoryExplorer52::Last?memExplorer.selected:mem;
            memorySelect(a&~(memExplorer.width-1u));
        }
        else if(x>=665)setView(DEBUG);
    }
}
