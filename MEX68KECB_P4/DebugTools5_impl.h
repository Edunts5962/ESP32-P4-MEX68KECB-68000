// debugger overlays. All actions run on the same application owner.
const char* watchMode(unsigned m){
    return m==1?"READ":m==2?"WRITE":m==3?"R/W":"OFF";
}
void debugToolsHeader(const char* label){
    title(28,88,label,mint);
}
bool drawDebugTools(){
    char b[180];
    if(editKind==EDIT_DIS_DETAIL){
        debugToolsHeader(tr("Instruction complete","Full instruction"));
        char ins[128],obj[25];
        mex_disassemble(editTarget,ins);
        mex_object(editTarget,obj);
        snprintf(b,sizeof b,"%06X  %s",editTarget,obj);
        TypeUI::bounded(25,140,750,b,amber,POLICE_22);
        TypeUI::bounded(25,190,750,ins,white,TypeUI::best(ins,750,50,POLICE_22));
        unsigned l=freeAddressLine(editTarget);
        if(l){
            snprintf(b,sizeof b,"Source L%u",l);
            TypeUI::bounded(25,245,750,b,mint,POLICE_18);
        }
        button(25,340,235,50,"BP");
        button(275,340,245,50,tr("Jusqu ici","Run to here"));
        button(535,340,235,50,tr("Fermer","Close"));
        return true;
    }
    if(editKind==EDIT_COND23){
        debugToolsHeader(tr("Point d'arret conditionnel","Conditional breakpoint"));
        char reg[8];
        snprintf(b,sizeof b,"PC $%06X",condAddr23);
        button(25,145,365,48,b);
        snprintf(b,sizeof b,"%s",regName(condReg23,reg));
        button(405,145,365,48,b);
        snprintf(b,sizeof b,"%s (%s32)",condOps23[condCmp23],condCmp23>=6?"S":"U");
        button(25,210,365,48,b);
        snprintf(b,sizeof b,"$%08X",unsigned(condValue23));
        button(405,210,365,48,b);
        TypeUI::bounded(25,280,750,tr("Comparer Dn/An avant instruction ; valeurs non signees.","Compare Dn/An before instruction; unsigned values."),white,POLICE_18);
        TypeUI::bounded(25,305,750,tr("Un seul BP conditionnel, distinct des 12 BP simples.","One conditional BP, separate from 12 ordinary BP."),mint,POLICE_18);
        button(25,350,240,50,tr("Appliquer","Apply"),green);
        button(280,350,240,50,tr("Desactiver","Disable"),red);
        button(535,350,235,50,tr("Annuler","Cancel"));
        return true;
    }
    if(editKind==EDIT_STEP_OUT23){
        debugToolsHeader("STEP OUT - RTS / LINK A6 / RTE");
        unsigned target=0,stack=0;
        bool ok=ready&&mex_step_out_target26(stepOutMode26,&target,&stack);
        for(unsigned i=0;i<3;++i)button(25+i*253,135,245,44,
        i==0?"RTS (A7)":i==1?"LINK A6":"RTE (6 B)",stepOutMode26==i?green:blue);
        if(ok)snprintf(b,sizeof b,"PC %08X | SP %08X",target,stack);
        else snprintf(b,sizeof b,"STOP / valid RAM frame required");
        TypeUI::bounded(25,195,750,b,amber,POLICE_22);
        TypeUI::bounded(25,235,750,stepOutMode26==0?tr("A7 pointe sur le retour RTS.","A7 points to the RTS return."):
        stepOutMode26==1?tr("Cadre LINK A6 intact ; retour a A6+4.","Intact LINK A6 frame; return at A6+4."):
        tr("Trame RTE standard 6 octets, pas bus/adresse.","Standard 6-byte RTE frame, not bus/address error."),white,POLICE_18);
        TypeUI::bounded(25,275,750,tr("Confirmer le type de pile ; aucune detection automatique.","Confirm the frame type; no automatic detection."),white,POLICE_18);
        button(25,340,365,50,tr("Confirmer STEP OUT","Confirm STEP OUT"),ok?blue:panel);
        button(405,340,365,50,tr("Annuler","Cancel"));
        return true;
    }
    if(editKind==EDIT_CLEAR_BP23){
        debugToolsHeader(tr("Effacer tous les points d'arret ?","Clear all breakpoints?"));
        TypeUI::bounded(25,180,750,tr("Les watchpoints restent inchanges.","Watchpoints remain unchanged."),white,POLICE_22);
        button(25,340,365,50,tr("Confirmer","Confirm"),red);
        button(405,340,365,50,tr("Annuler","Cancel"));
        return true;
    }
    if(editKind==EDIT_TRACE){
        snprintf(b,sizeof b,"Trace MC68000 %u/%u %s",mex_trace_count(),mex_trace_capacity(),mex_trace_enabled()?"ON":"OFF");
        debugToolsHeader(b);
        button(25,130,175,35,mex_trace_enabled()?"Trace OFF":"Trace ON");
        button(210,130,175,35,tr("Effacer","Clear"));
        button(395,130,175,35,"- PAGE");
        button(580,130,195,35,"+ PAGE");
        if(!mex_trace_count())TypeUI::bounded(25,190,750,tr("Trace vide : activer, fermer puis STEP ou RUN.","Empty trace: enable, close, then STEP or RUN."),mint,POLICE_22);
        for(unsigned i=0;i<8;i++){
            MexTraceEntry e{
            };
            if(!mex_trace_detail(tracePage+i,&e))break;
            snprintf(b,sizeof b,"%3u  %06X > %06X  %s  %s  %s",tracePage+i+1,e.address,e.next_pc,e.object,e.instruction,e.completed?"":"!UNWIND");
            TypeUI::bounded(25,178+i*30,750,b,white,TypeUI::best(b,750,28,POLICE_18));
        }
        return true;
    }
    if(editKind==EDIT_WATCH){
        debugToolsHeader(tr("Surveillance memoire","Memory watchpoints"));
        button(25,130,750,40,tr("Liste des points d'arret (12)","Breakpoint list (12)"));
        for(unsigned i=0;i<MEX_WATCH_SLOTS;i++){
            unsigned m=mex_watchpoint_slot_mode(i);
            snprintf(b,sizeof b,"%u : %06X",i+1,mex_watchpoint_slot_address(i));
            button(25,183+i*51,360,45,b);
            button(395,183+i*51,140,45,watchMode(m),m?green:panel);
            snprintf(b,sizeof b,"%u B",mex_watchpoint_width27(i));
            button(545,183+i*51,105,45,b,m?blue:panel);
            button(660,183+i*51,115,45,"OFF");
        }
        if(mex_watchpoint_hit_mode())snprintf(b,sizeof b,"HIT %u %06X %s = %02X | PC %06X",mex_watchpoint_hit_slot()+1,mex_watchpoint_hit_address(),watchMode(mex_watchpoint_hit_mode()),mex_watchpoint_hit_value(),mex_watchpoint_hit_pc());
        else snprintf(b,sizeof b,"STOP : address / mode / 1-2-4 B / OFF");
        TypeUI::bounded(25,400,750,b,amber,POLICE_16);
        return true;
    }
    if(editKind==EDIT_BP_LIST){
        debugToolsHeader(tr("Points d'arret - toucher pour retirer","Breakpoints - tap to remove"));
        button(25,130,365,40,tr("Ajouter adresse","Add address"));
        button(405,130,365,40,"Watchpoints");
        for(unsigned i=0;i<12;i++){
            unsigned a;
            if(!mex_breakpoint_at(i,&a))break;
            snprintf(b,sizeof b,"%02u  %06X",i+1,a);
            button(25+(i%3)*253,181+(i/3)*53,245,48,b,red);
        }
        button(25,395,365,39,tr("Effacer tous les BP","Clear all BP"));
        button(405,395,365,39,tr("BP conditionnel","Conditional BP"),mex_conditional_address()!=UINT32_MAX?green:blue);
        return true;
    }
    if(editKind==EDIT_STACK){
        debugToolsHeader(tr("Pile MC68000 - lecture seule","MC68000 stack - read only"));
        unsigned sr=mex_reg(MEX_SR);
        for(unsigned bank=0;bank<2;bank++){
            unsigned sp=mex_reg(bank?MEX_SSP:MEX_USP);
            snprintf(b,sizeof b,"%s %08X %s",bank?"SSP":"USP",sp,((sr&0x2000)!=0)==(bank!=0)?"[A7]":"");
            button(25+bank*380,130,365,40,b);
            for(unsigned i=0;i<7;i++){
                uint64_t a=uint64_t(sp)+i*4;
                bool ok=!(sp&1)&&a<=0xfffffcu&&mex_ram_range(unsigned(a),4);
                if(ok){
                    unsigned v=0;
                    for(unsigned j=0;j<4;j++)v=(v<<8)|unsigned(mex_peek(unsigned(a)+j));
                    snprintf(b,sizeof b,"%06X : %08X",unsigned(a),v);
                }
                else snprintf(b,sizeof b,"%08llX : --------",(unsigned long long)a);
                TypeUI::bounded(30+bank*380,183+i*29,355,b,i==0?mint:white,POLICE_18);
            }
        }
        button(25,395,365,38,tr("Dump USP","USP dump"));
        button(405,395,365,38,tr("Dump SSP","SSP dump"));
        return true;
    }
    if(editKind==EDIT_IRQ){
        debugToolsHeader("IRQ / Exceptions MC68000");
        unsigned sr=mex_reg(MEX_SR);
        snprintf(b,sizeof b,"IPL %u | IRQ line %u | pending %u | last %u",(sr>>8)&7,mex_irq_line(),mex_pending_irq(),mex_last_irq());
        TypeUI::bounded(25,127,750,b,mint,POLICE_20);
        for(unsigned i=0;i<7;i++){
            snprintf(b,sizeof b,"IRQ %u",i+1);
            button(25+i*108,157,101,43,b);
        }
        button(25,210,365,40,"SR / CCR");
        button(405,210,365,40,"STOP",red);
        const auto* irq=mex_irq_observation();
        if(irq->stage){
            snprintf(b,sizeof b,"IRQ #%u stage %u level %u vector %u%s",irq->sequence,irq->stage,irq->level,irq->vector,irq->fallback?" fallback":"");
            TypeUI::bounded(25,267,750,b,amber,POLICE_18);
            snprintf(b,sizeof b,"PC %08X > %08X | SP %08X",irq->pc_before,irq->handler,irq->sp_after);
            TypeUI::bounded(25,293,750,b,white,POLICE_18);
        }
        const auto* ex=mex_exception_observation();
        if(ex->sequence){
            snprintf(b,sizeof b,"EXC #%u vector %u | PPC %08X > %08X",ex->sequence,ex->vector,ex->origin,ex->handler);
            TypeUI::bounded(25,326,750,b,amber,POLICE_18);
        }
        else TypeUI::bounded(25,326,750,tr("Aucune exception synchrone observee","No synchronous exception observed"),muted,POLICE_18);
        TypeUI::bounded(25,365,750,*mex_fault()?mex_fault():tr("STOP : injection IRQ puis arret a l'entree du vecteur","STOP: inject IRQ then halt at vector entry"),white,POLICE_18);
        return true;
    }
    return false;
}
bool tapDebugTools(int x,int y){
    if(editKind==EDIT_COND23){
        if(y>=145&&y<193){
            if(x>=25&&x<390)openEdit(EDIT_COND_ADDRESS23);
            else if(x>=405&&x<770)condReg23=(condReg23+1)%16;
        }
        else if(y>=210&&y<258){
            if(x>=25&&x<390)condCmp23=(condCmp23+1)%10;
            else if(x>=405&&x<770)openEdit(EDIT_COND_VALUE23);
        }
        else if(y>=350&&y<400){
            if(x>=25&&x<265){
                if(mex_conditional_set_ex(condAddr23,condReg23,condCmp23,condValue23)){
                    editKind=EDIT_BP_LIST;
                    notice(tr("Point d'arret conditionnel actif","Conditional BP OK"));
                }
                else notice(tr("Point d'arret conditionnel refuse","Conditional BP refused"));
            }
            else if(x>=280&&x<520&&ready&&mex_is_stopped()){
                mex_conditional_clear();
                editKind=EDIT_BP_LIST;
                notice(tr("Point d'arret conditionnel retire","Conditional BP OFF"));
            }
            else if(x>=535&&x<770)editKind=EDIT_BP_LIST;
        }
        return true;
    }
    if(editKind==EDIT_STEP_OUT23||editKind==EDIT_CLEAR_BP23){
        if(editKind==EDIT_STEP_OUT23&&y>=135&&y<179&&x>=25&&x<776){
            unsigned i=(x-25)/253;
            if(i<3&&(x-25)%253<245)stepOutMode26=i;
            return true;
        }
        if(y>=340&&y<390){
            if(x>=405&&x<770)editKind=-1;
            else if(x>=25&&x<390){
                if(editKind==EDIT_STEP_OUT23){
                    if(!debugStepOut23(stepOutMode26))notice(tr("Sortie de sous-programme refusee","STEP OUT refused"));
                }
                else if(ready&&mex_is_stopped()){
                    mex_breakpoint_clear();
                    mex_conditional_clear();
                    editKind=EDIT_BP_LIST;
                    notice(tr("Points d'arret effaces","BP cleared"));
                }
                else notice(tr("Arreter le CPU","STOP required"));
            }
        }
        return true;
    }
    if(editKind==EDIT_DIS_DETAIL){
        if(y>=340&&y<390){
            if(x>=25&&x<260)debugBP(editTarget);
            else if(x>=275&&x<520){
                if(!debugRunTo20(editTarget))notice(tr("Execution jusqu'a adresse refusee","RUN TO refused"));
            }
            else if(x>=535&&x<770)editKind=-1;
        }
        return true;
    }
    if(editKind==EDIT_TRACE){
        if(y>=130&&y<165){
            if(x<200){
                if(!mex_is_stopped())notice(tr("Arreter le CPU","STOP required"));
                else mex_trace_enable(!mex_trace_enabled());
            }
            else if(x<390){
                if(mex_trace_clear())tracePage=0;
                else notice(tr("Arreter le CPU","STOP required"));
            }
            else if(x<575)tracePage=tracePage>=8?tracePage-8:0;
            else if(tracePage+8<mex_trace_count())tracePage+=8;
        }
        return true;
    }
    if(editKind==EDIT_WATCH){
        if(y>=130&&y<170){
            editKind=EDIT_BP_LIST;
            return true;
        }
        if(y>=183&&y<387){
            unsigned i=(y-183)/51;
            if(i>=MEX_WATCH_SLOTS)return true;
            if(!mex_is_stopped()){
                notice(tr("Arreter le CPU","STOP required"));
                return true;
            }
            if(x<390){
                watchSlot=i;
                openEdit(EDIT_WATCH_ADDR);
            }
            else if(x>=395&&x<535){
                unsigned mode=mex_watchpoint_slot_mode(i);
                if(!mode){
                    watchSlot=i;
                    openEdit(EDIT_WATCH_ADDR);
                }
                else if(!mex_watchpoint_set_range27(i,mex_watchpoint_slot_address(i),mode%3+1,mex_watchpoint_width27(i)))notice(tr("Surveillance refusee","Watch refused"));
            }
            else if(x>=545&&x<650){
                const unsigned mode=mex_watchpoint_slot_mode(i), width=mex_watchpoint_width27(i);
                if(!mode)notice(tr("Choisir une adresse","Set address first"));
                else if(!mex_watchpoint_set_range27(i,mex_watchpoint_slot_address(i),mode,width==4?1:width*2))notice(tr("Plage surveillee refusee","Watch range refused"));
            }
            else if(x>=660&&x<775&&!mex_watchpoint_set_slot(i,0,0))notice(tr("Surveillance refusee","Watch refused"));
        }
        return true;
    }
    if(editKind==EDIT_BP_LIST){
        if(y>=395&&y<434&&x>=25&&x<775){
            if(x>=405)openCond23();
            else if(x<390){
                if(ready&&mex_is_stopped())openEdit(EDIT_CLEAR_BP23);
                else notice(tr("Arreter le CPU","STOP required"));
            }
            return true;
        }
        if(y>=130&&y<170){
            if(x<390){
                if(mex_is_stopped())openEdit(EDIT_BP_ADDR);
                else notice(tr("Arreter le CPU","STOP required"));
            }
            else editKind=EDIT_WATCH;
        }
        else if(y>=181&&y<393&&x>=25&&x<778){
            unsigned i=(y-181)/53*3+(x-25)/253,a;
            if(mex_breakpoint_at(i,&a))debugBP(a);
        }
        return true;
    }
    if(editKind==EDIT_STACK){
        if(y>=130&&y<170){
            startRegEdit(x<390?MEX_USP:MEX_SSP);
        }
        else if(y>=395&&y<433){
            unsigned sp=mex_reg(x<390?MEX_USP:MEX_SSP);
            if(sp<=0xffffffu){
                mem=min(sp&0xfffff0u,0xffff50u);
                editKind=-1;
            }
        }
        return true;
    }
    if(editKind==EDIT_IRQ){
        if(y>=157&&y<200&&x>=25&&x<781){
            unsigned level=(x-25)/108+1;
            if(!mex_is_stopped()||!mex_irq(level,1))notice(tr("IRQ refusee : arret, masque ou attente","IRQ refused: STOP / mask / pending"));
            else{
                debugCompare=false;
                disFollow=true;
                notice("IRQ requested; stop at handler");
            }
        }
        else if(y>=210&&y<250){
            if(x<390)editKind=EDIT_FLAGS;
            else mex_pause();
        }
        return true;
    }
    return false;
}
