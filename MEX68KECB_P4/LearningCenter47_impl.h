// one pedagogical entry point. The real CPU and loaded-source snapshot
// are reused under the existing UI/CPU lock. No synthetic results, no SD writes.
static unsigned learnPage47=0;// 0 center, 1 catalog, 2 workshop
static unsigned learnTheme47=0, learnOffset47=0;
static unsigned workKind47=0, workIndex47=0;// 0 Academy, 1 Atlas
static unsigned atlasGroup47=0;
static bool workConfirm47=false;
static uint32_t workConfirmAt47=0;
static char workResult47[160]{
};
static const char* workName47(){
    return workKind47?atlas44[workIndex47].filename:studioExamples42[workIndex47].name;
}
static const char* workSource47(){
    return workKind47?atlas44[workIndex47].source:studioExamples42[workIndex47].source;
}
static const char* workGoal47(){
    return workKind47?(en?atlas44[workIndex47].en:atlas44[workIndex47].fr):(en?studioExamples42[workIndex47].en:studioExamples42[workIndex47].fr);
}
static bool workLoaded47(){
    return ready&&powerOn&&entryKnown&&entryAsmMap41&&loadedMapValid&&!ramUncertain32&&loadedSource33&&
    !strcmp(programName,workName47())&&!strcmp(loadedSource33->text,workSource47());
}
static bool workIntact47(){
    return workLoaded47()&&mex_is_stopped()&&loadedSource33->intact([](unsigned a){return mex_peek(a);});
}
static bool workFinish47(){
    if(!workIntact47()||*mex_fault())return false;
    const unsigned pc=mex_reg(MEX_PC)&0xffffffu;
    return freeAddressLine(pc)&&mex_peek(pc)==0x60&&mex_peek(pc+1)==0xfe;
}
static void workReport47(const char* msg){
    snprintf(workResult47,sizeof workResult47,"%s",msg);
    dirty=true;
}
static void learnHome47(){
    learnPage47=0;
    workConfirm47=false;
    atlasReturnDebug47=false;
    setView(LEARN);
}
static unsigned lessonTheme47(unsigned i){
    // Themes, not invented difficulty ratings. Each of the 74 lessons occurs once.
    if(i>=51&&i<=61)return 6;
    if(i==6||i==7||(i>=25&&i<=27)||(i>=43&&i<=46)||(i>=48&&i<=50))return 5;
    if(i==5||(i>=22&&i<=24)||i==40||i==47||i==73)return 4;
    if((i>=14&&i<=21)||i==63||(i>=66&&i<=70))return 3;
    if(i<=2||(i>=28&&i<=38)||i==62||i==71||i==72)return 2;
    return 1;
}
static const char* themeLabel47(unsigned t){
    const char* fr[]={
        "Tous","Bases / memoire","Calcul","Bits / logique","Boucles / sauts","Pile / adressage","Peripheriques"
    };
    const char* eng[]={
        "All","Basics / memory","Arithmetic","Bits / logic","Loops / branches","Stack / addressing","Peripherals"
    };
    return en?eng[t]:fr[t];
}
static unsigned catalogIndex47(unsigned rank){
    for(unsigned i=0;i<studioExampleCount;++i)if(!learnTheme47||lessonTheme47(i)==learnTheme47){
        if(!rank)return i;
        --rank;
    }
    return studioExampleCount;
}
static unsigned catalogCount47(){
    unsigned n=0;
    for(unsigned i=0;i<studioExampleCount;++i)if(!learnTheme47||lessonTheme47(i)==learnTheme47)++n;
    return n;
}
static void openWork47(unsigned kind,unsigned index){
    if((kind==0&&index>=studioExampleCount)||(kind==1&&index>=atlasCount44)||kind>1)return;
    workKind47=kind;
    workIndex47=index;
    if(!kind)lesson17=index;
    else atlasIndex44=index;
    learnPage47=2;
    workConfirm47=false;
    workResult47[0]=0;
    setView(LEARN);
    dirty=true;
}
static bool workPrepare47(bool confirmed,bool discardBasic){
    if(!discardBasic&&protectBasic49()){
        workReport47(message);
        return false;
    }
    if(view!=LEARN||learnPage47!=2||!ready||!powerOn||basicSending||basicWaitTutor38||TapeAudio9::playing||port2Active15||tape46Busy()||*mex_fault()){
        workReport47(tr("Terminer le transfert ou corriger la carte.","Finish the transfer or correct the machine."));
        return false;
    }
    if(!confirmed){
        workConfirm47=true;
        workConfirmAt47=millis();
        dirty=true;
        return true;
    }
    workConfirm47=false;
    if(!srecData||!seen){
        workReport47(tr("Memoire assembleur indisponible","Assembler memory unavailable"));
        return false;
    }
    if(!sourceMap)sourceMap=static_cast<uint16_t*>(heap_caps_malloc(8192u*sizeof(uint16_t),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT));
    if(!sourceMap){
        workReport47(tr("Memoire PSRAM insuffisante","Insufficient PSRAM"));
        return false;
    }
    // Shared work buffers are reused; invalidate any pending build, not the draft.
    asm32.assembled(false);
    freeResult={
    };
    MexAsmResult result{
    };
    if(!mex_assemble_text_mapped(workSource47(),srecData,seen,&result,sourceMap,8192)){
        workReport47(tr("Assemblage de l'exemple refuse","Example assembly refused"));
        return false;
    }
    if(!loadedSource33){
        void* p=heap_caps_malloc(sizeof(LoadedSource33),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if(!p){
            workReport47(tr("Memoire PSRAM insuffisante","Insufficient PSRAM"));
            return false;
        }
        loadedSource33=new(p) LoadedSource33;
    }
    // Only the explicit confirmation above authorizes replacement of the shared RAM.
    mex_pause();
    if(!loadObject52(srecData,seen,result.span,result.entry)){
        workReport47(tr("Chargement refuse","Load refused"));
        return false;
    }
    loadedSource33->capture(workSource47(),sourceMap,srecData,seen,result.span);
    asm32.forget();
    basicLoadedKnown32=false;
    ramUncertain32=false;
    loadedMapValid=true;
    entryKnown=true;
    entryAsmMap41=true;
    entryPC=result.entry;
    mem=entryPC&0xfffff0u;
    debugCompare=false;
    disFollow=true;
    doubleRow=-1;
    snprintf(programName,sizeof programName,"%.75s",workName47());
    // New exercise begins with deterministic data/address registers. Shared RAM
    // outside the object and peripherals are NOT represented as a clean sandbox.
    for(unsigned i=MEX_D0;i<=MEX_A6;++i)mex_set_debug_register(MexRegister(i),0);
    // Recapture entry after register initialization for consistent replay.
    if(!mex_capture_entry())workReport47(tr("Pret ; rejeu indisponible","Ready; replay unavailable"));
    else workReport47(tr("Pret : appuyer sur STEP","Ready: press STEP"));
    dirty=true;
    return true;
}
static bool workRequest51(){
    if(!basicActive()&&!protectedObject52())return workPrepare47(false);
    if(view!=LEARN||learnPage47!=2||!ready||!powerOn||*mex_fault())return false;
    if(transitionPending50)return false;
    transitionWorkKind51=workKind47;
    transitionWorkIndex51=workIndex47;
    requestTransition50(Transition50::Workshop);
    return transitionPending50;
}
static void resumeWorkshop51(){
    const unsigned kind=transitionWorkKind51,index=transitionWorkIndex51;
    if(kind>1||(kind==0&&index>=studioExampleCount)||(kind==1&&index>=atlasCount44)){
        setView(tutorOrigin47);
        if(mex_is_stopped())mex_resume();
        return;
    }
    openWork47(kind,index);
    transitionOutcome51=workPrepare47(true,true);
    if(!transitionOutcome51&&basicActive()&&mex_is_stopped())mex_resume();
}
static bool workStep47(){
    if(view!=LEARN||learnPage47!=2||!workIntact47()||basicSending||TapeAudio9::playing||*mex_fault()){
        workReport47(tr("Preparer l'exercice avant STEP","Prepare the exercise before STEP"));
        return false;
    }
    if(workFinish47()){
        workReport47(tr("Fin atteinte : verifier l'objectif","End reached: check the goal"));
        return true;
    }
    startStep(false);
    workResult47[0]=0;
    dirty=true;
    return debugCompare;
}
static bool workReplay47(){
    if(!workLoaded47()||!mex_is_stopped()||!replayEntry15()){
        workReport47(tr("Rejeu indisponible : preparer l'exercice","Replay unavailable: prepare the exercise"));
        return false;
    }
    workReport47(tr("Exercice restaure au debut","Exercise restored to start"));
    return true;
}
static bool workCheck47(){
    if(!workIntact47()){
        workReport47(tr("Preparer et arreter cet exercice","Prepare and stop this exercise"));
        return false;
    }
    if(!workFinish47()){
        workReport47(tr("Continuer avec STEP jusqu'a FIN","Continue with STEP until FIN"));
        return false;
    }
    if(!workKind47){
        const bool ok=academyCheck136(int(workIndex47),true);
        workReport47(ok?tr("Objectif atteint !","Goal achieved!"):academyResult136);
        message[0]=0;
        return ok;
    }
    const auto& a=atlas44[workIndex47];
    if(!a.expectedKnown||a.guided){
        workReport47(tr("Observation guidee : pas de verdict automatique","Guided observation: no automatic verdict"));
        return false;
    }
    char b[96];
    const unsigned actual=mex_reg(MEX_D0);
    const bool ok=actual==a.expectedD0;
    snprintf(b,sizeof b,"D0 %08lX / %08lX : %s",(unsigned long)actual,(unsigned long)a.expectedD0,ok?"OK":tr("a revoir","review"));
    workReport47(b);
    return ok;
}
static unsigned atlasGroupFor47(unsigned i){
    const char c=atlas44[i].mnemonic[0];
    return c<='B'?1:c<='I'?2:c<='M'?3:c<='R'?4:5;
}
static unsigned atlasRank47(unsigned index){
    unsigned rank=0;
    for(unsigned i=0;i<index;++i)if(!atlasGroup47||atlasGroupFor47(i)==atlasGroup47)++rank;
    return rank;
}
static unsigned atlasAt47(unsigned rank){
    for(unsigned i=0;i<atlasCount44;++i)if(!atlasGroup47||atlasGroupFor47(i)==atlasGroup47){
        if(!rank)return i;
        --rank;
    }
    return atlasCount44;
}
static void atlasGroupSelect47(unsigned group){
    atlasGroup47=group;
    atlasIndex44=atlasAt47(0);
    atlasConfirm44=false;
    dirty=true;
}
static void showKnowledge47(bool atlas){
    atlasMode44=atlas;
    atlasList44=atlas;
    atlasReturnDebug47=false;
    atlasGroup47=0;
    atlasConfirm44=false;
    setView(KNOWLEDGE);
}
static void drawLearning47(){
    char b[180];
    if(view==LEARN&&learnPage47==0){
        const char* labels[]={
            tr("Comprendre","Understand"),tr("Instructions MC68000","MC68000 instructions"),tr("Pratiquer","Practice")
        };
        const char* desc[]={
            tr("Registres, memoire, architecture","Registers, memory, architecture"),tr("74 fiches, opcodes et exemples","74 cards, opcodes and examples"),tr("74 exercices : assembler, STEP, observer","74 lessons: assemble, STEP, observe")
        };
        for(unsigned i=0;i<3;++i){
            const int y=66+int(i)*111;
            rect_arrondi(14,y,772,99,7,blue);
            TypeUI::bounded(32,y+13,736,labels[i],white,POLICE_30);
            TypeUI::bounded(32,y+55,736,desc[i],white,POLICE_20);
        }
        snprintf(b,sizeof b,"%s %u / %u",tr("Ma progression :","My progress:"),academyProgress136.count(),studioExampleCount);
        TypeUI::bounded(18,410,764,b,mint,POLICE_22);
        return;
    }
    if(view==LEARN&&learnPage47==1){
        for(unsigned i=0;i<7;++i)button(12,65+i*49,238,44,themeLabel47(i),i==learnTheme47?green:blue);
        const unsigned total=catalogCount47();
        for(unsigned i=0;i<6;++i){
            const unsigned n=catalogIndex47(learnOffset47+i);
            if(n>=studioExampleCount)break;
            snprintf(b,sizeof b,"%c %02u  %s",academyProgress136.passed[n]?'+':' ',n+1,studioExampleTitle(n,en));
            button(262,65+i*49,526,44,b);
        }
        button(262,366,124,44,"<",learnOffset47?blue:panel);
        button(664,366,124,44,">",learnOffset47+6<total?blue:panel);
        snprintf(b,sizeof b,"%u-%u / %u",total?learnOffset47+1:0,min(learnOffset47+6,total),total);
        TypeUI::label(392,366,266,44,b,mint,POLICE_20);
        button(12,414,238,30,tr("Retour","Back"));
        return;
    }
    if(view==LEARN&&learnPage47==2){
        const bool same=workLoaded47(), stopped=same&&mex_is_stopped();
        snprintf(b,sizeof b,"%s %02u  %s",workKind47?tr("Instruction","Instruction"):tr("Exercice","Lesson"),workIndex47+1,workKind47?atlas44[workIndex47].mnemonic:studioExampleTitle(workIndex47,en));
        TypeUI::bounded(14,62,772,b,mint,POLICE_22);
        TypeUI::bounded(14,92,772,workGoal47(),white,POLICE_18);
        rect_arrondi(14,121,398,235,6,panel);
        rect_arrondi(420,121,366,235,6,panel);
        TypeUI::bounded(22,128,382,tr("Code de l'exercice","Exercise code"),mint,POLICE_18);
        unsigned current=stopped?freeAddressLine(mex_reg(MEX_PC)&0xffffffu):0;
        unsigned first=current>3?current-2:1, row=1, shown=0;
        for(const char* p=workSource47();*p&&shown<5;++row){
            const char* q=strchr(p,'\n');
            if(!q)q=p+strlen(p);
            if(row>=first){
                const size_t n=std::min<size_t>(size_t(q-p),100);
                snprintf(b,sizeof b,"%c %.*s",row==current?'>':' ',int(n),p);
                if(row==current)rect_arrondi(20,157+int(shown)*35,386,32,3,green);
                TypeUI::bounded(24,163+int(shown)*35,378,b,white,POLICE_18);
                ++shown;
            }
            p=*q?q+1:q;
        }
        if(stopped){
            char ins[128]{
            };
            mex_disassemble(mex_reg(MEX_PC)&0xffffffu,ins);
            snprintf(b,sizeof b,"PC $%06lX",(unsigned long)(mex_reg(MEX_PC)&0xffffffu));
            TypeUI::bounded(430,129,344,b,mint,POLICE_22);
            TypeUI::bounded(430,160,344,ins,white,POLICE_18);
            const unsigned sr=mex_reg(MEX_SR);
            snprintf(b,sizeof b,"X%u N%u Z%u V%u C%u",!!(sr&16),!!(sr&8),!!(sr&4),!!(sr&2),!!(sr&1));
            TypeUI::bounded(430,190,344,b,amber,POLICE_18);
            const auto* effect=mex_step_effect();
            if(workKind47){
                snprintf(b,sizeof b,"D0 %08lX",(unsigned long)mex_reg(MEX_D0));
                TypeUI::bounded(430,220,344,b,white,POLICE_22);
                snprintf(b,sizeof b,"D1 %08lX",(unsigned long)mex_reg(MEX_D1));
                TypeUI::bounded(430,250,344,b,white,POLICE_18);
                if(effect&&effect->completed){
                    snprintf(b,sizeof b,"D0 %08lX > %08lX",(unsigned long)effect->before[MEX_D0],(unsigned long)effect->after[MEX_D0]);
                    TypeUI::bounded(430,280,344,b,mint,POLICE_16);
                }
            }
            else {
                const auto& ref=Academy136::lessons[workIndex47];
                for(unsigned j=0;j<ref.count;++j){
                    const auto& c=ref.checks[j];
                    char name[16],tmp[8];
                    if(c.target<=MEX_SSP)snprintf(name,sizeof name,"%s",regName(c.target,tmp));
                    else snprintf(name,sizeof name,"$%06X",c.target);
                    uint32_t val=0;
                    const bool ok=Academy136::matches(c,val);
                    snprintf(b,sizeof b,"%s %08lX",name,(unsigned long)val);
                    TypeUI::bounded(430,218+int(j)*30,344,b,ok?mint:white,POLICE_18);
                }
            }
            if(effect&&effect->completed){
                snprintf(b,sizeof b,"STEP $%06X > $%06X",effect->address,effect->next_pc);
                TypeUI::bounded(22,334,382,b,mint,POLICE_16);
            }
        }
        else TypeUI::bounded(430,155,344,same?tr("Instruction en cours...","Instruction running..."):tr("Exercice non charge","Exercise not loaded"),white,POLICE_20);
        const bool intact=stopped&&workIntact47(), finished=intact&&workFinish47();
        const bool step= intact&&!finished&&!basicSending&&!TapeAudio9::playing&&!*mex_fault();
        const bool replay=stopped&&mex_entry_available();
        button(14,366,142,42,tr("Retour","Back"));
        button(164,366,178,42,tr("Preparer","Prepare"),intact?blue:green);
        button(350,366,138,42,"STEP",step?green:panel);
        button(496,366,142,42,tr("Rejouer","Replay"),replay?blue:panel);
        button(646,366,140,42,tr("Verifier","Check"),finished?green:panel);
        TypeUI::bounded(14,416,772,workResult47[0]?workResult47:(workKind47&&atlas44[workIndex47].guided?tr("Exemple sensible : STEP et observation","Sensitive example: STEP and observe"):(!intact?tr("1. Preparer l exercice","1. Prepare the exercise"):finished?tr("3. Verifier le resultat","3. Check the result"):tr("2. STEP : observer les changements","2. STEP: observe changes"))),amber,POLICE_16);
        if(workConfirm47){
            rect_arrondi(25,114,750,258,8,studioDark);
            title(42,128,tr("Preparer cet exercice ?","Prepare this exercise?"),mint);
            TypeUI::bounded(42,180,716,tr("La RAM active et le point de rejeu seront remplaces.","Active RAM and replay point will be replaced."),white,POLICE_20);
            TypeUI::bounded(42,215,716,tr("Les brouillons et fichiers restent intacts.","Drafts and files remain intact."),white,POLICE_20);
            TypeUI::bounded(42,248,716,tr("Sauvegarder le programme charge avant si necessaire.","Save the loaded program first if necessary."),amber,POLICE_18);
            button(42,304,350,48,tr("Preparer l'exercice","Prepare exercise"),green);
            button(408,304,350,48,tr("Annuler","Cancel"));
        }
        return;
    }
    if(view==KNOWLEDGE){
        if(atlasMode44){
            if(atlasList44){
                unsigned start=atlasIndex44/16*16;
                for(unsigned i=0;i<16 && start+i<atlasCount44;++i)
                button(14+(i%4)*195,66+(i/4)*70,187,58,atlas44[start+i].mnemonic);
                button(14,355,150,45,"<");
                button(172,355,456,45,tr("Connaissances","Knowledge"));
                button(636,355,150,45,">");
                snprintf(b,sizeof b,"%u-%u / %u",start+1,min(start+16,atlasCount44),atlasCount44);
                TypeUI::bounded(14,410,772,b,mint,POLICE_18);
            }
            else{
                const auto& item=atlas44[atlasIndex44];
                TypeUI::bounded(20,66,760,item.mnemonic,amber,POLICE_30);
                TypeUI::bounded(20,115,760,en?item.en:item.fr,white,POLICE_22);
                TypeUI::bounded(20,160,760,item.example,mint,POLICE_22);
                snprintf(b,sizeof b,"%s: %s",tr("Code machine","Machine code"),item.object);
                TypeUI::bounded(20,200,760,b,white,POLICE_22);
                snprintf(b,sizeof b,"X N Z V C : %s",item.flags);
                TypeUI::bounded(20,240,760,b,white,POLICE_18);
                TypeUI::bounded(20,270,760,item.guided?tr("Exemple sensible : STEP uniquement recommande","Sensitive example: STEP recommended"):tr("U: intact R: calcule S: cumul C: condition ?: indefini","U: unchanged R: result S: sticky C: conditional ?: undefined"),amber,POLICE_16);
                button(14,315,150,48,"<");
                button(172,315,456,48,tr("Liste A-Z","A-Z list"));
                button(636,315,150,48,">");
                button(14,380,772,45,atlasConfirm44&&atlasConfirmIndex44==atlasIndex44&&millis()-atlasConfirmTime44<5000?tr("Confirmer remplacement du brouillon","Confirm draft replacement"):tr("Ouvrir exemple ASM integre","Open built-in ASM example"),green);
            }
            return;
        }
        const auto& c=knowledgeCards17[knowledge17];
        button(14,79,74,40,"<");
        button(712,79,74,40,">");
        TypeUI::bounded(100,90,606,en?c.en:c.fr,mint,POLICE_22);
        rect_arrondi(14,132,772,234,6,panel);
        for(unsigned i=0;i<5;++i)TypeUI::bounded(28,145+i*43,740,en?c.linesEN[i]:c.linesFR[i],white,POLICE_22);
        button(14,380,378,52,tr("Apprendre / Academy","Learn / Academy"));
        button(408,380,378,52,tr("Atlas MC68000","MC68000 atlas"),green);
    }
}
static void tapLearning47(int x,int y){
    auto hit=[&](int a,int b,int w,int h){
        return studioHit(x,y,a,b,w,h);
    };
    if(view==LEARN&&learnPage47==0){
        if(hit(14,66,772,99))showKnowledge47(false);
        else if(hit(14,177,772,99))showKnowledge47(true);
        else if(hit(14,288,772,99)){
            learnPage47=1;
            learnOffset47=0;
        }
        return;
    }
    if(view==LEARN&&learnPage47==1){
        for(unsigned i=0;i<7;++i)if(hit(12,65+i*49,238,44)){
            learnTheme47=i;
            learnOffset47=0;
            return;
        }
        for(unsigned i=0;i<6;++i)if(hit(262,65+i*49,526,44)){
            const unsigned n=catalogIndex47(learnOffset47+i);
            if(n<studioExampleCount)openWork47(0,n);
            return;
        }
        if(hit(262,366,124,44)&&learnOffset47>=6)learnOffset47-=6;
        else if(hit(664,366,124,44)&&learnOffset47+6<catalogCount47())learnOffset47+=6;
        else if(hit(12,414,238,30))learnHome47();
        return;
    }
    if(view==LEARN&&learnPage47==2){
        if(workConfirm47){
            if(hit(42,304,350,48)&&millis()-workConfirmAt47<15000u)workPrepare47(true);
            else if(hit(408,304,350,48)||millis()-workConfirmAt47>=15000u)workConfirm47=false;
            return;
        }
        if(hit(14,366,142,42)){
            if(workKind47){
                atlasMode44=true;
                atlasList44=false;
                setView(KNOWLEDGE);
            }
            else learnPage47=1;
        }
        else if(hit(164,366,178,42))workRequest51();
        else if(hit(350,366,138,42)&&workIntact47()&&!workFinish47()&&!basicSending&&!TapeAudio9::playing&&!*mex_fault())workStep47();
        else if(hit(496,366,142,42)&&workLoaded47()&&mex_is_stopped()&&mex_entry_available())workReplay47();
        else if(hit(646,366,140,42)&&workFinish47())workCheck47();
        return;
    }
    if(view==KNOWLEDGE){
        if(atlasMode44){
            if(atlasList44){
                unsigned start=atlasIndex44/16*16;
                for(unsigned i=0;i<16 && start+i<atlasCount44;++i)if(hit(14+(i%4)*195,66+(i/4)*70,187,58)){
                    atlasIndex44=start+i;
                    atlasList44=false;
                    atlasConfirm44=false;
                    return;
                }
                if(hit(14,355,150,45))atlasIndex44=start>=16?start-16:0;
                else if(hit(636,355,150,45)&&start+16<atlasCount44)atlasIndex44=start+16;
                else if(hit(172,355,456,45))atlasMode44=false;
            }
            else{
                if(hit(14,315,150,48)&&atlasIndex44){
                    --atlasIndex44;
                    atlasConfirm44=false;
                }
                else if(hit(636,315,150,48)&&atlasIndex44+1<atlasCount44){
                    ++atlasIndex44;
                    atlasConfirm44=false;
                }
                else if(hit(172,315,456,48)){
                    atlasList44=true;
                    atlasConfirm44=false;
                }
                else if(hit(14,380,772,45)){
                    if(atlasConfirm44&&atlasConfirmIndex44==atlasIndex44&&millis()-atlasConfirmTime44<5000){
                        atlasConfirm44=false;
                        atlasOpen44(atlasIndex44);
                    }
                    else{
                        atlasConfirm44=true;
                        atlasConfirmIndex44=atlasIndex44;
                        atlasConfirmTime44=millis();
                        notice(tr("Retoucher pour remplacer le brouillon ASM","Tap again to replace ASM draft"));
                    }
                }
            }
            return;
        }
        if(hit(14,79,74,40)&&knowledge17) --knowledge17;
        else if(hit(712,79,74,40)&&knowledge17+1<sizeof(knowledgeCards17)/sizeof(*knowledgeCards17))++knowledge17;
        else if(hit(14,380,378,52))learnHome47();
        else if(hit(408,380,378,52)){
            atlasMode44=true;
            atlasList44=true;
            atlasConfirm44=false;
        }
    }
}
