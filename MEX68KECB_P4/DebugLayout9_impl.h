// Spacious MC68000 pages. The compact summary remains available by menu.
// All changes use the existing protected edit/step/breakpoint handlers.
unsigned debugPage9=3;// 0 registers, 1 code, 2 memory, 3 overview
static constexpr StudioRC3::Cell allRegisters57{
    590,322,196,29
};
StudioRC3::Cell reg9(unsigned i){
    return {
        14+int(i/4)*195,159+int(i%4)*46,187,42
    };
}
// Keep the entry visible for short examples while following the true PC.
unsigned summaryStart41(unsigned pc){
    if(!entryKnown||!loadedMapValid||!mex_is_stopped()||pc<entryPC)return pc;
    unsigned a=entryPC;
    for(unsigned i=0;i<5;++i){
        if(a==pc)return entryPC;
        if(a>pc||!freeAddressLine(a))break;
        char ins[128];
        unsigned n=mex_disassemble(a,ins);
        if(n<2||n>10||(n&1))break;
        a+=n;
    }
    return pc;
}
void drawDebugRC3(){
    if(!ready){
        title(15,70,tr("ROM requise","ROM required"),amber);
        return;
    }
    char b[180];
    snprintf(b,sizeof b,"%.24s | %s",loadedIdentity43(),mex_is_stopped()?tr("Arrete","Stopped"):tr("En cours","Running"));
    TypeUI::bounded(14,51,320,b,amber,TypeUI::best(b,320,24,POLICE_20));
    for(unsigned i=16;i<18;i++){
        char r[8];
        snprintf(b,sizeof b,i==MEX_SR?"%s %04X":"%s %08X",regName(i,r),mex_reg(MexRegister(i)));
        auto c=StudioRC3::reg(i);
        rect_arrondi(c.x,c.y,c.w,c.h,4,panel);
        TypeUI::label(c.x,c.y,c.w,c.h,b,debugCompare&&mex_is_stopped()&&mex_reg(MexRegister(i))!=priorRegs[i]?amber:white,POLICE_22);
    }
    const char* ops[]={
        "RUN","STOP","OVER","STEP"
    };
    const Icons40::Symbol opIcons[]={
        Icons40::Play,Icons40::Stop,Icons40::Over,Icons40::Step
    };
    const bool halted=mex_is_stopped();
    const uint16_t opColors[]={
        halted?green:panel,halted?panel:red,halted?blue:panel,halted?blue:panel
    };
    for(unsigned i=0;i<4;i++)iconButton40(14+i*195,77,187,38,ops[i],opIcons[i],opColors[i]);
    const char* tabs[]={
        tr("Registres","Registers"),"Code",tr("Memoire","Memory"),tr("Synthese","Overview")
    };
    const Icons40::Symbol viewIcons[]={
        Icons40::Registers,Icons40::Code,Icons40::Memory,Icons40::Summary
    };
    for(unsigned i=0;i<4;i++)iconButton40(14+i*195,119,187,34,tabs[i],viewIcons[i],debugPage9==i?green:panel);
    if(debugPage9==0){
        for(unsigned i=0;i<16;i++){
            auto c=reg9(i);
            char r[8];
            auto v=mex_reg(MexRegister(i));
            rect_arrondi(c.x,c.y,c.w,c.h,5,rgb(28,92,122));
            rect_arrondi(c.x+2,c.y+2,c.w-4,c.h-4,4,studioDark);
            TypeUI::label(c.x+2,c.y,39,c.h,regName(i,r),mint,POLICE_22);
            snprintf(b,sizeof b,"%08X",v);
            TypeUI::label(c.x+41,c.y,c.w-43,c.h,b,debugCompare&&mex_is_stopped()&&v!=priorRegs[i]?amber:white,POLICE_22);
        }
        unsigned sr=mex_reg(MEX_SR);
        const char* f[]={
            "X","N","Z","V","C"
        };
        for(unsigned i=0;i<5;i++){
            snprintf(b,sizeof b,"%s%u",f[i],!!(sr&(16u>>i)));
            button(14+i*87,346,80,40,b,sr&(16u>>i)?green:panel);
        }
        snprintf(b,sizeof b,"S%u  T%u  I%u",!!(sr&0x2000),!!(sr&0x8000),(sr>>8)&7);
        button(449,346,213,40,b);
        button(669,346,116,40,"IRQ");
        for(unsigned i=18;i<20;i++){
            char r[8];
            snprintf(b,sizeof b,"%s %08X",regName(i,r),mex_reg(MexRegister(i)));
            button(14+(i-18)*390,391,382,35,b,debugCompare&&mex_is_stopped()&&mex_reg(MexRegister(i))!=priorRegs[i]?rgb(106,82,28):panel);
        }
    }
    else if(debugPage9==1){
        button(14,158,240,32,disFollow?tr("Adresse libre","Browse address"):tr("Suivre PC","Follow PC"));
        button(262,158,240,32,"PC -> ASM");
        button(510,158,275,32,tr("Points d'arret","Breakpoints"));
        unsigned pc=mex_reg(MEX_PC)&0xffffffu,a=disFollow?pc:disAddress;
        for(unsigned i=0;i<6;i++){
            int y=195+i*38;
            disRows[i]=a;
            char ins[128],obj[25];
            unsigned n=mex_disassemble(a,ins);
            mex_object(a,obj);
            rect_arrondi(14,y,771,36,3,a==pc?panel:doubleRow==int(i)&&editTarget==a?rgb(48,85,116):studioDark);
            snprintf(b,sizeof b,"%c%c%06X",a==pc?'>':' ',mex_has_breakpoint(a)?'*':' ',a);
            TypeUI::bounded(20,y+7,120,b,a==pc?mint:amber,POLICE_22);
            TypeUI::bounded(145,y+9,175,obj,muted,POLICE_18);
            unsigned line=mex_is_stopped()?freeAddressLine(a):0;
            if(line){
                snprintf(b,sizeof b,"L%u",line);
                TypeUI::bounded(318,y+9,52,b,mint,POLICE_16);
            }
            else if(loadedMapValid&&mex_is_stopped())TypeUI::bounded(318,y+9,52,tr("Hors","Other"),muted,POLICE_16);
            TypeUI::bounded(375,y+5,405,ins,a==pc?mint:white,TypeUI::best(ins,405,32,POLICE_22));
            a=(a+(n?n:2))&0xffffffu;
        }
    }
    else if(debugPage9==2){
        button(14,158,160,36,tr("Explorateur","Explorer"));
        button(180,158,100,36,"PC");
        button(286,158,100,36,"SP");
        snprintf(b,sizeof b,"DUMP %06X",mem);
        button(392,158,393,36,b);
        for(unsigned row=0;row<4;row++){
            int y=200+row*54;
            unsigned a=mem+row*16;
            snprintf(b,sizeof b,"%06X",a);
            TypeUI::bounded(16,y+5,105,b,mint,POLICE_22);
            for(unsigned col=0;col<16;col++){
                int v=mex_peek(a+col);
                snprintf(b,sizeof b,v<0?"--":"%02X",v);
                auto color=debugCompare&&mex_is_stopped()&&mem==beforeMemAddress&&v!=beforeMem[row*16+col]?amber:white;
                TypeUI::label(120+col*41,y,41,36,b,color,POLICE_22);
            }
            char ascii[17];
            for(unsigned col=0;col<16;col++){
                int v=mex_peek(a+col);
                ascii[col]=v>=32&&v<127?char(v):'.';
            }
            ascii[16]=0;
            TypeUI::bounded(120,y+35,660,ascii,muted,POLICE_16);
        }
    }
    else if(debugPage9==3){
        // A compact listing follows the real PC, independent of the Code browser.
        const unsigned pc=mex_reg(MEX_PC)&0xffffffu;
        unsigned addr=summaryStart41(pc);
        TypeUI::bounded(22,158,116,tr("Adresse","Address"),muted,POLICE_18);
        TypeUI::bounded(148,158,216,tr("Code objet","Object code"),muted,POLICE_18);
        TypeUI::bounded(370,158,410,tr("Instruction","Instruction"),muted,POLICE_18);
        for(unsigned i=0;i<5;++i){
            const int y=181+int(i)*28;
            char ins[128],obj[25];
            unsigned n=mex_disassemble(addr,ins);
            mex_object(addr,obj);
            rect_arrondi(14,y,772,26,3,addr==pc?rgb(20,108,101):studioDark);
            snprintf(b,sizeof b,"%c%c%06X",addr==pc?'>':' ',mex_has_breakpoint(addr)?'*':' ',addr);
            TypeUI::bounded(20,y+3,122,b,addr==pc?white:mint,POLICE_20);
            TypeUI::bounded(148,y+3,218,obj,addr==pc?white:muted,TypeUI::best(obj,218,23,POLICE_20));
            const bool outside=loadedMapValid&&mex_is_stopped()&&!freeAddressLine(addr);
            TypeUI::bounded(370,y+2,outside?320:408,ins,outside&&addr!=pc?muted:white,TypeUI::best(ins,outside?320:408,25,POLICE_22));
            if(outside)TypeUI::bounded(699,y+5,80,tr("Hors src","Outside"),muted,POLICE_16);
            addr=(addr+(n?n:2))&0xffffffu;
        }
        unsigned ids[19],count=0;
        if(debugCompare&&mex_is_stopped()){
            for(unsigned id=0;id<20;++id)
            if(id!=MEX_PC&&mex_reg(MexRegister(id))!=priorRegs[id])ids[count++]=id;
        }
        snprintf(b,sizeof b,"%s (%u)",tr("Registres modifies","Changed registers"),count);
        TypeUI::bounded(14,325,510,b,mint,POLICE_20);
        button(allRegisters57.x,allRegisters57.y,allRegisters57.w,allRegisters57.h,tr("Tous les registres","All registers"));
        if(!count){
            TypeUI::bounded(20,365,760,!mex_is_stopped()?tr("Comparaison disponible a STOP","Comparison available at STOP"):debugCompare?tr("Aucun registre modifie","No register changed"):tr("Executer STEP pour comparer","Use STEP to compare"),muted,POLICE_20);
        }
        for(unsigned i=0;i<count&&i<4;++i){
            unsigned id=ids[i],v=mex_reg(MexRegister(id));
            int x=14+(i%2)*390,y=352+(i/2)*34;
            rect_arrondi(x,y,382,32,4,panel);
            char r[8];
            snprintf(b,sizeof b,"%s %08X > ",regName(id,r),priorRegs[id]);
            const auto& f=POLICE_20;
            int px=x+7;
            texte(px,y+5,b,f,muted);
            px+=largeur_texte(b,f);
            for(int shift=24;shift>=0;shift-=8){
                char byte[3];
                snprintf(byte,sizeof byte,"%02X",unsigned((v>>shift)&255u));
                texte(px,y+5,byte,f,((v^priorRegs[id])>>shift)&255u?amber:white);
                px+=largeur_texte(byte,f);
            }
        }
        if(count>4){
            snprintf(b,sizeof b,"+%u",count-4);
            TypeUI::bounded(530,329,55,b,amber,POLICE_18);
        }

    }
    if(mex_watchpoint_hit_mode())snprintf(b,sizeof b,"WATCH %u %06X",mex_watchpoint_hit_slot()+1,mex_watchpoint_hit_address());
    else if(mex_breakpoint_hit()!=UINT32_MAX)snprintf(b,sizeof b,"BP %06X",mex_breakpoint_hit());
    else if(*mex_fault())snprintf(b,sizeof b,"%s",mex_fault());
    else if(mex_is_stopped()&&!message[0]&&debugCompare&&mex_step_effect()&&mex_step_effect()->completed)snprintf(b,sizeof b,"%s %06X",tr("Prochain PC :","Next PC:"),mex_reg(MEX_PC)&0xffffffu);
    else snprintf(b,sizeof b,"%s",message[0]?message:(mex_is_stopped()?tr("Arrete","Stopped"):tr("En cours","Running")));
    TypeUI::bounded(14,427,770,b,amber,POLICE_13);
    const char* bottom[4][4]={
        {
            "Source","Flags","IRQ",tr("Recommencer","Restart")
        },{
            "Source","BP PC",tr("PC au debut","PC to entry"),tr("Recommencer","Restart")
        },{
            "Source",tr("Memoire PC","Memory PC"),tr("Memoire SP","Memory SP"),tr("Recommencer","Restart")
        },{
            "Source",tr("Recommencer","Restart"),"Trace",tr("Point entree","Set entry")
        }
    };
    const Icons40::Symbol bottomIcons[4][4]={
        {
            Icons40::Code,Icons40::Registers,Icons40::Irq,Icons40::Back
        },{
            Icons40::Code,Icons40::Bug,Icons40::Back,Icons40::Back
        },{
            Icons40::Code,Icons40::Memory,Icons40::Stack,Icons40::Back
        },{
            Icons40::Code,Icons40::Back,Icons40::Trace,Icons40::Settings
        }
    };
    for(unsigned i=0;i<4;i++){
        const bool restart=(debugPage9==3?i==1:i==3);
        iconButton40(14+i*157,443,150,35,bottom[debugPage9][i],bottomIcons[debugPage9][i],restart&&(!entryKnown||!mex_entry_available())?panel:blue);
    }
}
void debugTapRC3(int x,int y){
    if(!ready)return;
    if(y>=49&&y<75){
        if(x>=340&&x<560)startRegEdit(MEX_PC);
        else if(x>=564&&x<784)startRegEdit(MEX_SR);
        return;
    }
    if(y>=77&&y<115&&x>=14&&x<786&&(x-14)%195<187){
        unsigned i=(x-14)/195;
        replayConfirm=false;
        doubleRow=-1;
        message[0]=0;
        if(i==0){
            if(mex_is_stopped()){
                captureDebugBefore();
                debugCompare=mex_resume();
                if(!debugCompare)notice(tr("Execution refusee","Run refused"));
            }
        }
        else if(i==1){
            disFollow=true;
            mex_pause();
        }
        else if(mex_is_stopped())startStep(i==2);
        return;
    }
    if(y>=119&&y<153&&x>=14&&x<786&&(x-14)%195<187){
        debugPage9=(x-14)/195;
        doubleRow=-1;
        replayConfirm=false;
        return;
    }
    if(y>=443&&y<478&&x>=14&&x<642&&(x-14)%157<150){
        unsigned i=(x-14)/157;
        if(i==0){
            debugSource();
            return;
        }
        if(debugPage9==0){
            if(i==1)openEdit(EDIT_FLAGS);
            else if(i==2)openEdit(EDIT_IRQ);
            else debugTapCompact9(250,460);
        }
        else if(debugPage9==1){
            if(i==1)debugBP(mex_reg(MEX_PC));
            else if(i==2)debugTapCompact9(80,460);
            else debugTapCompact9(250,460);
        }
        else if(debugPage9==2){
            if(i==1)debugMemoryJump20(mex_reg(MEX_PC));
            else if(i==2)debugMemoryJump20(mex_reg(MEX_A7));
            else debugTapCompact9(250,460);
        }
        else {
            if(i==1)debugTapCompact9(250,460);
            else if(i==2){
                tracePage=0;
                openEdit(EDIT_TRACE);
            }
            else debugTapCompact9(630,460);
        }
        return;
    }
    replayConfirm=false;
    if(debugPage9==3){
        if(allRegisters57.hit(x,y)){
            debugPage9=0;
            doubleRow=-1;
        }
        else if(x>=14&&x<786&&(x-14)%390<382&&y>=352&&y<420&&(y-352)%34<32&&debugCompare&&mex_is_stopped()){
            unsigned index=unsigned((y-352)/34)*2+(x>=404),found=0;
            for(unsigned id=0;id<20;++id){
                if(id==MEX_PC||mex_reg(MexRegister(id))==priorRegs[id])continue;
                if(found++==index){
                    startRegEdit(id);
                    break;
                }
            }
        }
        return;
    }
    if(debugPage9==0){
        for(unsigned i=0;i<16;i++)if(reg9(i).hit(x,y)){
            startRegEdit(i);
            return;
        }
        if(y>=346&&y<386){
            if(x>=14&&x<442&&(x-14)%87<80){
                unsigned i=(x-14)/87;
                if(i<5)flagToggle(i);
            }
            else if(x>=669&&x<785)openEdit(EDIT_IRQ);
            else if(x>=449&&x<662)openEdit(EDIT_FLAGS);
        }
        if(y>=391&&y<426){
            if(x>=14&&x<396)startRegEdit(MEX_USP);
            else if(x>=404&&x<786)startRegEdit(MEX_SSP);
        }
    }
    else if(debugPage9==1){
        if(y>=158&&y<190){
            if(x<254){
                if(disFollow)openEdit(EDIT_DIS_ADDR);
                else{
                    disFollow=true;
                    doubleRow=-1;
                }
            }
            else if(x<502)debugSource();
            else openEdit(EDIT_BP_LIST);
            return;
        }
        if(x>=14&&x<785&&y>=195&&y<423&&(y-195)%38<36){
            debugDisTap20((y-195)/38);
        }
    }
    else{
        if(y>=158&&y<194){
            if(x<174)setView(MEM);
            else if(x<280){
                debugMemoryJump20(mex_reg(MEX_PC));
                disFollow=true;
            }
            else if(x<386)debugMemoryJump20(mex_reg(MEX_A7));
            else openEdit(EDIT_ADDRESS);
            mem=min(mem,0xffff50u);
            return;
        }
        if(y>=200&&y<416&&x>=120&&x<776&&(y-200)%54<36)startByteEdit(mem+unsigned((y-200)/54)*16+unsigned((x-120)/41));
    }
}
