// live web controller. Same Arduino loop owns TFT, web and Musashi.
// Explicit create-new SD source export only. Never format. S-Record validation retained.
void jsonText(String &s,const char* text){
    s+='"';
    for(const unsigned char* p=(const unsigned char*)text;*p;p++){
        if(*p=='"'||*p=='\\'){
            s+='\\';
            s+=char(*p);
        }
        else if(*p<32){
            char b[7];
            snprintf(b,sizeof b,"\\u%04x",unsigned(*p));
            s+=b;
        }
        else s+=char(*p);
    }
    s+='"';
}
void jsonNum(String& s,uint64_t v){
    char b[24];
    snprintf(b,sizeof b,"%llu",(unsigned long long)v);
    s+=b;
}
void webReply(int code,const char* text){
    web.sendHeader("Cache-Control","no-store");
    web.send(code,"text/plain; charset=utf-8",text);
}
void webDebugFields(String& s){
    s+=",\"dbg\":{";
    s+="\"approx24\":";
    s+=(!disFollow&&disApproximate24)?"true":"false";
    s+=',';
    s+="\"status20\":";
    jsonText(s,ready?mex_debug_status20():"ROM");
    s+=",\"follow20\":";
    s+=disFollow?"true":"false";
    s+=",\"page20\":";
    jsonNum(s,debugPage9);
    s+=",\"writable20\":[";
    for(unsigned i=0;i<64;i++){
        if(i)s+=',';
        s+=ready&&mex_ram_range(mem+i,1)?"true":"false";
    }
    s+=']';
    s+=",";
    s+="\"traceOn\":";
    s+=ready&&mex_trace_enabled()?"true":"false";
    s+=",\"traceCount\":";
    jsonNum(s,ready?mex_trace_count():0);
    s+=",\"traceCapacity\":";
    jsonNum(s,mex_trace_capacity());
    s+=",\"tracePage\":";
    jsonNum(s,tracePage);
    s+=",\"trace\":[";
    if(ready&&view==DEBUG)for(unsigned i=0;i<8;i++){
        MexTraceEntry e{
        };
        if(!mex_trace_detail(tracePage+i,&e))break;
        if(i)s+=',';
        s+='[';
        jsonNum(s,e.address);
        s+=',';
        jsonNum(s,e.next_pc);
        s+=',';
        jsonText(s,e.instruction);
        s+=',';
        jsonNum(s,e.changed);
        s+=',';
        jsonNum(s,e.completed);
        s+=']';
    }
    s+="],\"bp\":[";
    if(ready)for(unsigned i=0;i<mex_breakpoint_count();i++){
        unsigned a;
        if(!mex_breakpoint_at(i,&a))break;
        if(i)s+=',';
        jsonNum(s,a);
    }
    s+="],\"cond23\":[";
    jsonNum(s,ready?mex_conditional_address():UINT32_MAX);
    s+=',';
    jsonNum(s,ready?mex_conditional_reg():0);
    s+=',';
    jsonNum(s,ready?mex_conditional_compare():0);
    s+=',';
    jsonNum(s,ready?mex_conditional_value():0);
    s+=',';
    jsonNum(s,ready?mex_conditional_hit():0);
    s+="],\"watch\":[";
    for(unsigned i=0;i<MEX_WATCH_SLOTS;i++){
        if(i)s+=',';
        s+='[';
        jsonNum(s,ready?mex_watchpoint_slot_address(i):0);
        s+=',';
        jsonNum(s,ready?mex_watchpoint_slot_mode(i):0);
        s+=',';
        jsonNum(s,ready?mex_watchpoint_width27(i):1);
        s+=']';
    }
    s+="],\"watchHit\":[";
    jsonNum(s,ready?mex_watchpoint_hit_mode():0);
    s+=',';
    jsonNum(s,ready?mex_watchpoint_hit_address():0);
    s+=',';
    jsonNum(s,ready?mex_watchpoint_hit_value():0);
    s+=']';
    s+=",\"irq\":[";
    const auto* irq=mex_irq_observation();
    jsonNum(s,ready?mex_irq_line():0);
    s+=',';
    jsonNum(s,ready?irq->stage:0);
    s+=',';
    jsonNum(s,ready?irq->level:0);
    s+=',';
    jsonNum(s,ready?irq->vector:0);
    s+=',';
    jsonNum(s,ready?irq->handler:0);
    s+=']';
    s+=",\"exception\":[";
    const auto* e=mex_exception_observation();
    jsonNum(s,ready?e->sequence:0);
    s+=',';
    jsonNum(s,ready?e->vector:0);
    s+=',';
    jsonNum(s,ready?e->origin:0);
    s+=',';
    jsonNum(s,ready?e->handler:0);
    s+=']';
    s+=",\"stacks\":[";
    for(unsigned bank=0;bank<2;bank++){
        if(bank)s+=',';
        s+='[';
        unsigned sp=ready?mex_reg(bank?MEX_SSP:MEX_USP):0;
        for(unsigned i=0;i<6;i++){
            if(i)s+=',';
            uint64_t a=uint64_t(sp)+i*4;
            if(!ready||(sp&1)||a>0xfffffcu||!mex_ram_range(unsigned(a),4))s+="null";
            else{
                unsigned v=0;
                for(unsigned j=0;j<4;j++)v=(v<<8)|unsigned(mex_peek(unsigned(a)+j));
                jsonNum(s,v);
            }
        }
        s+=']';
    }
    s+="],\"memoryChanged\":[";
    for(unsigned i=0;i<64;i++){
        if(i)s+=',';
        s+=ready&&mex_is_stopped()&&debugCompare&&mem==beforeMemAddress&&mex_peek(mem+i)!=beforeMem[i]?"true":"false";
    }
    s+="],\"fault\":";
    jsonText(s,ready?mex_fault():"");
    s+='}';
}
// Advanced memory controls share the TFT state; the debug dump remains byte-oriented.
void webMemoryFields(String& s){
    s+=",\"memory\":{\"first\":";
    jsonNum(s,memExplorer.first);
    s+=",\"last\":";
    jsonNum(s,memExplorer.last);
    s+=",\"width\":";
    jsonNum(s,memExplorer.width);
    s+=",\"cols\":";
    jsonNum(s,memExplorer.columns);
    s+=",\"rows\":";
    jsonNum(s,MemoryExplorer52::State::Rows);
    s+=",\"selected\":";
    jsonNum(s,memExplorer.selected);
    s+=",\"match\":";
    jsonNum(s,memExplorer.match);
    s+=",\"patternBytes\":";
    jsonNum(s,memExplorer.patternBytes);
    s+=",\"captured\":";
    s+=memExplorer.captured?"true":"false";
    s+=",\"region\":";
    jsonText(s,MemoryExplorer52::region(mem));
    s+=",\"changed\":[";
    for(unsigned i=0;i<memExplorer.pageBytes();++i){
        if(i)s+=',';
        unsigned a=mem+i;
        s+=ready&&memExplorer.contains(a)&&memExplorer.changed(a,mex_peek(a))?"true":"false";
    }
    s+="]}";
}
// Returns -1 for unrelated actions, 0 for rejected commands, 1 for accepted commands.
int webMemoryAction(const char* c){
    if(strncmp(c,"mem-",4))return -1;
    if(view!=MEM)return 0;
    uint32_t v=0;
    if(!strncmp(c,"mem-cols:",9)&&StudioRC3::parseHex(c+9,2,v)&&(v==8||v==16)){
        memExplorer.setColumns(v);
        mem=memExplorer.clamp(mem);
        return 1;
    }
    if(!strncmp(c,"mem-width:",10)&&StudioRC3::parseHex(c+10,1,v)&&(v==1||v==2||v==4)){
        memExplorer.width=v;
        return 1;
    }
    if(!strncmp(c,"mem-range:",10)){
        const char* sep=strchr(c+10,':');
        char a[7]{
        };
        uint32_t lo,hi;
        if(!sep||sep==c+10||sep-c-10>6)return 0;
        memcpy(a,c+10,sep-c-10);
        if(!StudioRC3::parseHex(a,6,lo)||!StudioRC3::parseHex(sep+1,6,hi)||!memExplorer.range(lo,hi))return 0;
        mem=memExplorer.clamp(lo);
        return 1;
    }
    if(!strcmp(c,"mem-prev")||!strcmp(c,"mem-next-page")){
        scrollMem(c[4]=='p'?-int(MemoryExplorer52::State::Rows):int(MemoryExplorer52::State::Rows));
        return 1;
    }
    if(!strcmp(c,"mem-clear")){
        memExplorer.captured=false;
        return 1;
    }
    if(!strncmp(c,"mem-select:",11)&&StudioRC3::parseHex(c+11,6,v)&&memExplorer.contains(v)&&v>=mem&&v-mem<memExplorer.pageBytes()){
        memExplorer.selected=v;
        return 1;
    }
    if(!ready||!mex_is_stopped())return 0;
    if(!strcmp(c,"mem-capture")){
        memoryCapture();
        return 1;
    }
    if(!strcmp(c,"mem-next-find")){
        memoryFind(true);
        return 1;
    }
    if(!strncmp(c,"mem-find:",9)){
        size_t n=strlen(c+9);
        if(!n||n>8||(n&1)||!StudioRC3::parseHex(c+9,8,v))return 0;
        memExplorer.setPattern(v,n/2);
        memoryFind(false);
        return 1;
    }
    if(!strncmp(c,"mem-poke:",9)){
        const char* sep=strchr(c+9,':');
        char a[7]{
        };
        uint32_t addr,value;
        if(!sep||sep==c+9||sep-c-9>6||strlen(sep)<4||sep[2]!=':')return 0;
        unsigned n=unsigned(sep[1]-'0');
        if(n!=memExplorer.width||(n!=1&&n!=2&&n!=4))return 0;
        memcpy(a,c+9,sep-c-9);
        if(!StudioRC3::parseHex(a,6,addr)||!StudioRC3::parseHex(sep+3,n*2,value))return 0;
        return memoryWrite(addr,n,value)?1:0;
    }
    return 0;
}
void webState(){
    Perf138::Scope measure(perf138.state, perfClock138);
    String s;
    s.reserve(11000);
    s+="{\"power\":";
    s+=powerOn?"true":"false";
    s+=",\"ready\":";
    s+=ready?"true":"false";
    s+=",\"running\":";
    s+=ready&&!mex_is_stopped()?"true":"false";
    s+=",\"en\":";
    s+=en?"true":"false";
    s+=",\"view\":";
    jsonNum(s,view);
    s+=",\"sd\":";
    s+=SafeSD::mounted?"true":"false";
    s+=",\"program\":";
    jsonText(s,programName);
    s+=",\"message\":";
    jsonText(s,message);
    s+=",\"rate\":";
    jsonNum(s,rate);
    s+=",\"cpu\":";
    jsonText(s,ready?mex_cpu_state():"ROM");
    s+=",\"entry\":";
    if(entryKnown)jsonNum(s,entryPC);
    else s+="null";
    char context[256];
    context32(context,sizeof context);
    s+=",\"context32\":";
    jsonText(s,context);
    char loaded63[110];
    loadedLabel43(loaded63,sizeof loaded63);
    s+=",\"loadedLabel63\":";
    jsonText(s,loaded63);
    s+=",\"loadedName63\":";
    jsonText(s,loadedMapValid&&!ramUncertain32?programName:"");
    s+=",\"loadedHash63\":";
    if(loadedMapValid&&!ramUncertain32&&loadedSource33){
        uint32_t hash63=2166136261u;
        for(const unsigned char* ch=(const unsigned char*)loadedSource33->text;*ch;++ch){
            hash63^=*ch;
            hash63*=16777619u;
        }
        jsonNum(s,hash63);
    }
    else s+="null";
    s+=",\"basicName32\":";
    jsonText(s,basicName32);
    s+=",\"basicPath32\":";
    jsonText(s,basicPath32);
    s+=",\"basicActive32\":";
    s+=basicActive()?"true":"false";
    s+=",\"machineKnown52\":";
    s+=protectedObject52()?"true":"false";
    s+=",\"transition51\":";
    if(transitionPending50&&editKind==EDIT_RETURN_TUTOR40){
        s+="{\"token\":";
        jsonNum(s,transitionToken51);
        s+=",\"title\":";
        jsonText(s,transitionLabel50(transition50));
        s+=",\"machine\":";
        s+=transitionMachine52?"true":"false";
        s+=",\"basicNew54\":";
        s+=transition50==Transition50::BasicNew?"true":"false";
        s+='}';
    }
    else s+="null";
    s+=",\"basicLoaded32\":";
    s+=basicLoadedKnown32&&basicLoadedRevision32==basicDraft.revision?"true":"false";
    s+=",\"asmRevision33\":";
    jsonNum(s,asm32.revision);
    s+=",\"asmSourceName33\":";
    jsonText(s,freeEditor?freeEditor->draft.name:"PROGRAM.ASM");
    s+=",\"asmModified33\":";
    s+=asm32.modified()?"true":"false";
    s+=",\"loadedSourceKnown33\":";
    s+=loadedMapValid?"true":"false";
    s+=",\"asmBuilt32\":";
    s+=asm32.canLoad()?"true":"false";
    s+=",\"asmBuild67\":";
    if(asm32.canLoad()){
        s+="{\"bytes\":";
        jsonNum(s,freeResult.bytes);
        s+=",\"entry\":";
        jsonNum(s,freeResult.entry);
        s+=",\"span\":";
        jsonNum(s,freeResult.span);
        s+='}';
    }
    else s+="null";
    s+=",\"asmLoaded32\":";
    s+=asm32.matches()&&loadedMapValid&&!ramUncertain32?"true":"false";
    s+=",\"port2Active15\":";
    s+=port2Active15?"true":"false";
    s+=",\"port2Size19\":";
    jsonNum(s,port2Size19);
    s+=",\"port2Sent19\":";
    jsonNum(s,port2Sent19);
    s+=",\"port2Result19\":";
    jsonText(s,port2Result19);
    s+=",\"port2Queue19\":";
    s+=port2Queue19?"true":"false";
    s+=",\"tapeSlot\":";
    jsonNum(s,tapeSlot9);
    s+=",\"tapePath\":";
    jsonText(s,tapePath9);
    s+=",\"tapeStatus\":";
    jsonText(s,TapeAudio9::status);
    s+=",\"tapeVolume\":";
    jsonNum(s,TapeAudio9::volume);
    s+=",\"tapePlaying\":";
    s+=TapeAudio9::playing?"true":"false";
    s+=",\"atlasFocusGeneration45\":";
    jsonNum(s,atlasFocusGeneration45);
    s+=",\"atlasFocusIndex45\":";
    jsonNum(s,atlasIndex44);
    s+=",\"tapeFace45\":";
    jsonNum(s,tapeFace45);
    s+=",\"tapeGeneration45\":";
    jsonNum(s,tapeGeneration45);
    s+=",\"tapeCanPrev45\":";
    s+=(tapeFace45&&tapePage44)?"true":"false";
    s+=",\"tapeMore45\":";
    s+=tapeMore44?"true":"false";
    s+=",\"tapePosition45\":[";
    for(unsigned i=0;i<4;++i){
        if(i)s+=',';
        jsonNum(s,tapePosition45[i]);
    }
    s+=']';
    s+=",\"tapeSummary135\":[";
    for(unsigned i=0;i<4;++i){
        if(i)s+=',';
        const auto& t=tapeSummary135[i];
        s+='[';
        jsonNum(s,t.checked?1:0);
        s+=',';
        jsonNum(s,t.readable?1:0);
        s+=',';
        jsonNum(s,t.bytes);
        s+=',';
        jsonNum(s,t.lines);
        s+=']';
    }
    s+=']';
    s+=",\"tapeNames44\":[";
    for(unsigned i=0;i<4;++i){
        if(i)s+=',';
        const char* name=strrchr(tapeSlots37[i],'/');
        jsonText(s,name?name+1:"");
    }
    s+=']';
    // the browser and the TFT read exactly the same transport state.
    s+=",\"k46\":";
    if(!k46)s+="null";
    else {
        const auto& t=*k46;
        s+="{\"bank\":";
        jsonNum(s,t.cassette);
        s+=",\"face\":";
        jsonNum(s,t.face);
        s+=",\"filter\":";
        jsonNum(s,t.filter);
        s+=",\"recordType\":";
        jsonNum(s,t.recType);
        s+=",\"manualRange\":";
        s+=t.manualRange?"true":"false";
        s+=",\"range\":[";
        jsonNum(s,t.rangeStart);
        s+=',';
        jsonNum(s,t.rangeEnd);
        s+=',';
        jsonNum(s,t.rangeEntry);
        s+=']';
        s+=",\"page\":";
        jsonNum(s,t.page);
        s+=",\"total\":";
        jsonNum(s,t.total);
        s+=",\"selected\":";
        jsonNum(s,t.selected);
        s+=",\"generation\":";
        jsonNum(s,t.generation);
        s+=",\"playSerial\":";
        jsonNum(s,t.playSerial);
        s+=",\"confirmation\":";
        jsonNum(s,t.confirmOp);
        s+=",\"position\":";
        jsonNum(s,t.wavMode&&TapeAudio9::info.rate?uint64_t(TapeAudio9::frames)*1000/TapeAudio9::info.rate:t.transport.pos);
        s+=",\"progress\":";
        jsonNum(s,tape46Percent());
        s+=",\"motion\":";
        jsonText(s,tape46MotionName());
        s+=",\"busy\":";
        s+=(tape46Busy()||TapeAudio9::playing)?"true":"false";
        s+=",\"fast\":";
        s+=t.fast?"true":"false";
        s+=",\"catalogOK\":";
        s+=t.catalogOK?"true":"false";
        s+=",\"audioUnavailable\":";
        s+=t.audioUnavailable?"true":"false";
        s+=",\"wav\":";
        s+=t.wavMode?"true":"false";
        s+=",\"source\":";
        jsonText(s,tape46SourceName(tape46RecordType()));
        s+=",\"labels\":[";
        for(unsigned i=0;i<K46::Count;++i){
            if(i)s+=',';
            jsonText(s,t.labels[i]);
        }
        s+=']';
        s+=",\"bankKnown\":";
        s+=t.bankKnown?"true":"false";
        s+=",\"bankCounts\":[";
        for(unsigned i=0;i<K46::Count;++i){
            if(i)s+=',';
            s+='[';
            jsonNum(s,t.bankCounts[i][0]);
            s+=',';
            jsonNum(s,t.bankCounts[i][1]);
            s+=']';
        }
        s+=']';
        s+=",\"bankProtected\":[";
        for(unsigned i=0;i<K46::Count;++i){
            if(i)s+=',';
            s+=t.bankProtectionUnknown[i]?"null":t.bankProtected[i]?"true":"false";
        }
        s+=']';
        s+=",\"recordName\":";
        jsonText(s,t.recordName);
        s+=",\"records\":[";
        for(unsigned i=0;i<t.rows;++i){
            if(i)s+=',';
            const auto& rec=t.record[i];
            s+="[";
            jsonNum(s,rec.ordinal);
            s+=',';
            jsonNum(s,rec.start);
            s+=',';
            jsonText(s,rec.title);
            s+=',';
            jsonText(s,tape46TypeLabel(rec.type));
            s+=',';
            jsonNum(s,rec.length);
            s+=']';
        }
        s+="]}";
    }
    s+=",\"tapeFrames135\":";
    jsonNum(s,TapeAudio9::frames);
    s+=",\"tapeTotal135\":";
    jsonNum(s,Wav::frameCount(TapeAudio9::info));
    s+=",\"tapeRate135\":";
    jsonNum(s,TapeAudio9::info.rate);
    s+=",\"tapeBits135\":";
    jsonNum(s,TapeAudio9::info.bits);
    s+=",\"tapeChannels135\":";
    jsonNum(s,TapeAudio9::info.channels);
    s+=",\"tapePeak15\":";
    jsonNum(s,TapeAudio9::peak);
    s+=",\"tapeStart15\":";
    jsonNum(s,TapeAudio9::startPercent);
    s+=",\"asmProfile42\":";
    jsonNum(s,asmProfile42);
    const auto check42=Assembly42::tutor(freeEditor?freeEditor->draft.text:nullptr);
    s+=",\"tutorCheckLine42\":";
    jsonNum(s,check42.line);
    s+=",\"tutorCheckReason42\":";
    jsonText(s,en?check42.reason:Assembly42::reasonFR(check42.reason));
    s+=",\"entryAvailable41\":";
    s+=ready&&entryKnown&&mex_entry_available()?"true":"false";
    s+=",\"priorRegs41\":[";
    for(unsigned i=0;i<20;++i){
        if(i)s+=',';
        jsonNum(s,priorRegs[i]);
    }
    s+=']';
    s+=",\"summaryDis41\":[";
    if(ready){
        unsigned a=summaryStart41(mex_reg(MEX_PC)&0xffffffu);
        for(unsigned i=0;i<5;++i){
            char ins[128],obj[25];
            unsigned n=mex_disassemble(a,ins);
            mex_object(a,obj);
            if(i)s+=',';
            s+='[';
            jsonNum(s,a);
            s+=',';
            jsonText(s,obj);
            s+=',';
            jsonText(s,ins);
            s+=',';
            s+=mex_has_breakpoint(a)?"true":"false";
            s+=']';
            a=(a+(n?n:2))&0xffffffu;
        }
    }
    s+=']';
    s+=",\"regs\":[";
    for(unsigned i=0;i<20;i++){
        if(i)s+=',';
        jsonNum(s,ready?mex_reg(MexRegister(i)):0);
    }
    s+="],\"changed\":[";
    for(unsigned i=0;i<20;i++){
        if(i)s+=',';
        s+=ready&&mex_is_stopped()&&debugCompare&&mex_reg(MexRegister(i))!=priorRegs[i]?"true":"false";
    }
    s+="],\"mem\":";
    jsonNum(s,mem);
    s+=",\"bytes\":[";
    for(unsigned i=0;i<176;i++){
        if(i)s+=',';
        int v=ready?mex_peek(mem+i):-1;
        if(v<0)s+="null";
        else jsonNum(s,unsigned(v));
    }
    s+="],\"dis\":[";
    if(ready){
        unsigned pc=disFollow?(mex_reg(MEX_PC)&0xffffffu):disAddress;
        for(int i=0;i<10;i++){
            char ins[128],obj[25];
            unsigned n=mex_disassemble(pc,ins);
            mex_object(pc,obj);
            if(i)s+=',';
            s+="[";
            jsonNum(s,pc);
            s+=',';
            jsonText(s,obj);
            s+=',';
            jsonText(s,ins);
            s+=',';
            s+=mex_has_breakpoint(pc)?"true":"false";
            s+=',';
            jsonNum(s,mex_is_stopped()?freeAddressLine(pc):0);
            s+=']';
            pc=(pc+(n?n:2))&0xffffffu;
        }
    }
    s+="],\"stack\":[";
    for(unsigned i=0;i<8;i++){
        if(i)s+=',';
        unsigned word;
        if(ready&&mex_stack_word(i*2,&word))jsonNum(s,word);
        else s+="null";
    }
    s+="],\"basicRevision\":";
    jsonNum(s,basicDraft.revision);
    s+=",\"basicSource\":";
    jsonText(s,basicDraft.text);
    s+=",\"basicSaved30\":";
    s+=(basicSavedKnown30&&basicSavedRevision30==basicDraft.revision)?"true":"false";
    s+=",\"basicStorage30\":";
    jsonText(s,basicStorage30);
    s+=",\"basicSending\":";
    s+=(basicSending||basicWaitTutor38)?"true":"false";
    s+=",\"basicSent\":";
    jsonNum(s,basicSent);
    s+=",\"basicTotal\":";
    jsonNum(s,basicTotal);
    s+=",\"termHistory\":[";
    for(unsigned i=0;i<termHistoryCount;++i){
        if(i)s+=',';
        jsonText(s,termHistory[i]);
    }
    s+=']';
    s+=",\"termRx\":";
    jsonNum(s,ready?mex_pending_input():0);
    s+=",\"termAscii\":";
    s+=termAscii?"true":"false";
    s+=",\"term\":";
    String term;
    term.reserve(5000);
    for(uint32_t i=terminal.first();i<=terminal.last();i++){
        term+=terminal.line(i);
        term+='\n';
    }
    jsonText(s,term.c_str());
    s+=",\"category\":";
    jsonNum(s,fileCategory);
    s+=",\"skip\":";
    jsonNum(s,fileSkip);
    s+=",\"folder\":";
    jsonText(s,fileFolder);
    s+=",\"fileRev\":";
    jsonNum(s,fileRevision);
    s+=",\"fileFilter16\":";
    jsonNum(s,fileFilter16);
    s+=",\"fileSort132\":";
    jsonNum(s,unsigned(fileSort132));
    s+=",\"fileTotal132\":";
    jsonNum(s,fileTotal132);
    s+=",\"fileSortFallback132\":";
    s+=fileSortFallback132?"true":"false";
    s+=",\"fileMode1321\":";
    jsonNum(s,fileMode1321);
    s+=",\"searchPartial1321\":";
    s+=searchPartial1321?"true":"false";
    s+=",\"searchQuery1321\":";
    jsonText(s,searchQuery1321);
    s+=",\"fileTreeTop16\":";
    jsonNum(s,fileTreeTop16);
    s+=",\"fileTreeTotal16\":";
    jsonNum(s,fileTreeTotal16);
    s+=",\"fileTreeLimited16\":";
    s+=fileTreeLimited16?"true":"false";
    s+=",\"fileTree\":[";
    for(unsigned i=0;i<fileTreeCount;i++){
        if(i)s+=',';
        jsonText(s,fileTree[i]);
    }
    s+=']';
    s+=",\"fileMore\":";
    s+=fileMore?"true":"false";
    s+=",\"sourceSDPath\":";
    jsonText(s,sourceSDPath);
    s+=",\"files\":[";
    for(unsigned i=0;i<entryCount;i++){
        if(i)s+=',';
        s+='[';
        jsonText(s,entries[i].name);
        s+=',';
        jsonNum(s,entries[i].bytes);
        s+=',';
        s+=entries[i].directory?"true":"false";
        s+=',';
        char fullPath[FileBrowser7::PathSize]{
        };
        filePath(i,fullPath);
        jsonText(s,fullPath);
        s+=',';
        s+=(fileCatalogues1321&&fileCatalogues1321->lists[0].find(fullPath)>=0)?"true":"false";
        s+=']';
    }
    s+="],\"pcLine\":";
    jsonNum(s,freePCLine());
    s+=",\"sourceName\":";
    jsonText(s,freeEditor?freeEditor->draft.name:"PROGRAM.ASM");
    s+=",\"flashReady\":";
    s+=studioStore.mounted?"true":"false";
    s+=",\"slots\":[";
    for(unsigned i=0;i<8;i++){
        if(i)s+=',';
        jsonText(s,studioNames[i]);
    }
    s+=']';
    s+=",\"draftCount\":";
    jsonNum(s,freeEditor?freeEditor->rows():0);
    s+=",\"freeMode\":";
    s+=freeMode?"true":"false";
    s+=",\"freeBytes\":";
    jsonNum(s,freeEditor?freeEditor->length():0);
    uint32_t hash11=2166136261u;
    if(freeEditor){
        for(const unsigned char* q=(const unsigned char*)freeEditor->draft.text;*q;++q)hash11=(hash11^*q)*16777619u;
    }
    s+=",\"sourceHash11\":";
    jsonNum(s,hash11);
    s+=",\"dma\":";
    jsonNum(s,heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA));
    s+=",\"heap\":";
    jsonNum(s,heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
    s+=",\"psram\":";
    jsonNum(s,heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    s+=",\"memory53\":{";
    s+="\"internalMin\":";
    jsonNum(s,heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
    s+=",\"internalLargest\":";
    jsonNum(s,heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT));
    s+=",\"dmaLargest\":";
    jsonNum(s,heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA));
    s+=",\"psramMin\":";
    jsonNum(s,heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM));
    s+=",\"psramLargest\":";
    jsonNum(s,heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM));
    s+='}';
    s+=",\"ppa\":";
    s+=Display::ppaAvailable()?"true":"false";
    s+=",\"ppaSelected\":";
    s+=(ppa&&Display::ppaAvailable())?"true":"false";
    s+=",\"doubleFB\":";
    s+=Display::doubleBuffered()?"true":"false";
    s+=",\"ppaFrames\":";
    jsonNum(s,Display::acceleratedFrames());
    s+=",\"cpuFrames\":";
    jsonNum(s,Display::softwareFrames());
    s+=",\"rotUs\":";
    jsonNum(s,resources.rotation.last);
    s+=",\"lcdUs\":";
    jsonNum(s,resources.transfer.last);
    s+=",\"syncErrors\":";
    jsonNum(s,Display::synchronizationFailures());
    s+=",\"partialFrames\":";
    jsonNum(s,Display::partialFrames());
    s+=",\"rotatedPixels\":";
    jsonNum(s,Display::lastRotatedPixels());
    s+=",\"deferredPolls\":";
    jsonNum(s,Display::deferredPolls());
    s+=",\"flashJedec\":";
    jsonNum(s,flashJedec);
    s+=",\"flashPhysical\":";
    jsonNum(s,flashPhysical);
    s+=",\"flashConfigured\":";
    jsonNum(s,flashConfigured);
    s+=",\"flashStatus\":";
    jsonText(s,flashReport.status());
    s+=",\"flashSamples\":";
    jsonNum(s,flashReport.count);
    s+=",\"flashInvalid\":";
    jsonNum(s,flashReport.invalid);
    s+=",\"flashMismatch\":";
    jsonNum(s,flashReport.mismatch);
    s+=",\"flashChanged\":";
    jsonNum(s,flashReport.changed);
    s+=",\"lcdReady\":";
    s+=Display::ready()?"true":"false";
    s+=",\"lcdFault\":";
    jsonText(s,Display::faultReason());
    s+=",\"dmaCompletions\":";
    jsonNum(s,Display::dmaCompletions());
    s+=",\"ppaBootQualified\":";
    s+=ppaBootQualified?"true":"false";
    s+=",\"ppaFailures\":";
    jsonNum(s,Display::ppaFailures());
    s+=",\"backlightFailures\":";
    jsonNum(s,Display::backlightFailures());
    s+=",\"sdMountUs\":";
    jsonNum(s,sdMountUs);
    s+=",\"wifiInitUs\":";
    jsonNum(s,wifiInitUs);
    s+=",\"loopPeakUs\":";
    jsonNum(s,resources.loop.peak);
    s+=",\"perf138\":{";
    const auto metric138=[&](const char* key,const ResourceDiag43::Timing& value,bool comma){
        if(comma)s+=',';
        jsonText(s,key);
        s+=":[";
        jsonNum(s,value.last);
        s+=',';
        jsonNum(s,value.peak);
        s+=',';
        jsonNum(s,value.count);
        s+=']';
    };
    metric138("period",perf138.period,false);
    metric138("touch",perf138.touch,true);
    metric138("audio",perf138.audio,true);
    metric138("serialTx",perf138.serialTx,true);
    metric138("serialRx",perf138.serialRx,true);
    metric138("fileList",perf138.fileList,true);
    metric138("search",perf138.search,true);
    metric138("state",perf138.state,true);
    metric138("work",resources.loop,true);
    metric138("cpu",resources.cpu,true);
    metric138("web",resources.web,true);
    metric138("draw",resources.draw,true);
    metric138("flash",resources.flash,true);
    s+=",\"slowPeriods\":";
    jsonNum(s,perf138.periodsOver100ms);
    s+=",\"diagMs\":";
    jsonNum(s,MEX_DIAG_REFRESH_MS);
    s+='}';
    const auto jsonCore139=[](String& out,int v){
        if(v<0)out+="-1";
        else jsonNum(out,unsigned(v));
    };
    s+=",\"core139\":{\"dual\":";
    s+=cpu139.active()?"true":"false";
    s+=",\"ui\":";
    jsonCore139(s,cpu139.uiCore());
    s+=",\"target\":";
    jsonCore139(s,cpu139.targetCore());
    s+=",\"actual\":";
    jsonCore139(s,cpuActualCore139);
    s+=",\"slices\":";
    jsonNum(s,cpuSlices139);
    s+=",\"stackHwm\":";
    jsonNum(s,cpuStack139);
    s+='}';
    s+=",\"qualification14\":{\"start\":";
    jsonText(s,cpu139.status());
    s+=",\"affinity\":";
    jsonText(s,qualification14.affinity(cpu139.active()));
    s+=",\"uptimeMs\":";
    jsonNum(s,millis());
    s+=",\"affinityErrors\":";
    jsonNum(s,qualification14.affinityErrors);
    s+=",\"runErrors\":";
    jsonNum(s,qualification14.runErrors);
    metric138("uiWait",qualification14.uiWait,true);
    metric138("workerWait",qualification14.workerWait,true);
    metric138("workerPeriod",qualification14.workerPeriod,true);
    s+='}';
    s+=",\"workspace141\":{\"mounted\":";
    s+=studioStore.mounted?"true":"false";
    s+=",\"pending\":";
    jsonNum(s,workspace141.mask);
    s+=",\"failed\":";
    jsonNum(s,workspace141.failed);
    s+=",\"restored\":";
    jsonNum(s,workspace141.restored);
    s+='}';
    s+=",\"settingsPage18\":";
    jsonNum(s,settingsPage18);
    s+=",\"pageGestures18\":";
    s+=pageGestures18?"true":"false";
    s+=",\"debugRefresh18\":";
    jsonNum(s,debugRefreshMs);
    s+=",\"wifiBoot18\":";
    s+=wifiBoot?"true":"false";
    s+=",\"radio18\":";
    s+=radio?"true":"false";
    s+=",\"ip18\":";
    jsonText(s,radio?WiFi.localIP().toString().c_str():"-");
    s+=",\"lcdMarkCount18\":";
    jsonNum(s,lcdMarkCount18);
    s+=",\"lcdMarkAt18\":";
    jsonNum(s,lcdMarkAt18);
    if(view==LEARN){
        s+=",\"work48\":{\"index\":";
        jsonNum(s,workIndex47);
        s+=",\"page\":";
        jsonNum(s,learnPage47);
        s+=",\"kind\":";
        jsonNum(s,workKind47);
        s+=",\"name\":";
        jsonText(s,learnPage47==2?workName47():"");
        s+=",\"source\":";
        jsonText(s,learnPage47==2?workSource47():"");
        s+=",\"goal\":";
        jsonText(s,learnPage47==2?workGoal47():"");
        s+=",\"result\":";
        jsonText(s,workResult47);
        s+=",\"loaded\":";
        s+=learnPage47==2&&workLoaded47()?"true":"false";
        s+=",\"stopped\":";
        s+=ready&&mex_is_stopped()?"true":"false";
        s+=",\"pc\":";
        jsonNum(s,ready?mex_reg(MEX_PC):0);
        s+=",\"d0\":";
        jsonNum(s,ready?mex_reg(MEX_D0):0);
        s+=",\"sr\":";
        jsonNum(s,ready?mex_reg(MEX_SR):0);
        s+='}';
    }

    s+=",\"lesson17\":";
    jsonNum(s,lesson17);
    s+=",\"lessonTitle17\":";
    jsonText(s,studioExampleTitle(lesson17,en));
    s+=",\"lessonGoal17\":";
    jsonText(s,en?studioExamples42[lesson17].en:studioExamples42[lesson17].fr);
    s+=",\"checkpoint17\":";
    s+=checkpointCompatible52()?"true":"false";
    s+=",\"autosave17\":";
    s+=autosaveEnabled?"true":"false";
    s+=",\"academyCount136\":";
    jsonNum(s,academyProgress136.count());
    s+=",\"academyResult136\":";
    jsonText(s,academyResult136);
    s+=",\"academyPassed136\":[";
    for(unsigned i=0;i<74;++i){
        if(i)s+=',';
        s+=academyProgress136.passed[i]?"true":"false";
    }
    s+=']';
    webDebugFields(s);
    if(view==MEM)webMemoryFields(s);
    s+='}';
    web.sendHeader("Cache-Control","no-store");
    web.send(200,"application/json",s);
}
bool allowedWeb(){
    return powerOn&&!basicWaitTutor38&&!calibrating&&!pressed&&!editActive()&&!menu&&!slide&&!restartArmed43&&!studioModal&&!editorMenu34&&!editorContext34&&!(view==BASIC&&basicPanel30);
}
// Native assembly workflow, optimistic concurrency on the firmware draft.
// A stale browser cannot replace a newer TFT draft or launch another image.
void webNative33(){
    if (!allowedWeb() || transitionPending50 || captureReady47 || tape46Busy() || basicSending || TapeAudio9::playing) {
        webReply(409,"TFT busy / POWER OFF");
        return;
    }
    if(asmProfile42){
        webReply(409,"Historical ASM profile: choose ClownAssembler explicitly or use TUTOR");
        return;
    }
    String body=web.arg("plain");
    const char* command=body.c_str();
    if (body.length()>8290 || strlen(command)!=body.length()) {
        webReply(400,"Invalid ASM request");
        return;
    }
    const char* colon=strchr(command,':');
    if (!colon || strlen(colon+1)<8) {
        webReply(400,"Missing ASM revision");
        return;
    }
    char token[9]{
    };
    memcpy(token,colon+1,8);
    uint32_t rev=0;
    if (!StudioRC3::parseHex(token,8,rev) || rev!=asm32.revision) {
        webReply(409,"Source TFT modifiee / TFT source changed");
        return;
    }
    const char* tail=colon+9;
    const bool build=colon-command==5&&!strncmp(command,"BUILD",5);
    if (build) {
        if (*tail!='\n') {
            webReply(400,"Missing ASM source");
            return;
        }
        const char* end=strchr(tail+1,'\n');
        if (!end || end-tail<=1 || end-tail>80) {
            webReply(400,"Invalid ASM name");
            return;
        }
        char name[80]{
        };
        memcpy(name,tail+1,size_t(end-tail-1));
        const char* source=end+1;
        if (!StudioDraft42::nameValid(name) || !FreeTextEditor::valid(source) || !ensureFreeEditor()) {
            webReply(400,"Invalid ASM name/source / 8192 B max");
            return;
        }
        checkpointCancel19();
        if (strcmp(source,freeEditor->draft.text) || strcmp(name,freeEditor->draft.name)) {
            if(freeEditor->length()&&asm32.modified()&&asm32.revision!=1&&strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
                webReply(409,"Unsaved ASM draft: confirm replacement first");
                return;
            }
            if (!importFree(source,name)) {
                webReply(409,"ASM draft refused");
                return;
            }
        }
        setView(ASM);
        if (!freeBuild(false)) {
            webReply(409,message);
            return;
        }
        char reply[20];
        snprintf(reply,sizeof reply,"%08lX",(unsigned long)asm32.revision);
        webReply(200,reply);
        return;
    }
    if (*tail!=':' || strlen(tail+1)!=8 || !freeEditor) {
        webReply(400,"Missing ASM source hash");
        return;
    }
    uint32_t expectedHash=0,actualHash=2166136261u;
    for (const unsigned char* q=(const unsigned char*)freeEditor->draft.text;*q;++q) actualHash=(actualHash^*q)*16777619u;
    if (!StudioRC3::parseHex(tail+1,8,expectedHash) || expectedHash!=actualHash) {
        webReply(409,"Source TFT modifiee / TFT source changed");
        return;
    }
    const bool save50=!strncmp(command,"SAVE_",5);
    const bool discard50=!strncmp(command,"DISCARD_",8);
    if(save50||discard50){
        const char* op=command+(save50?5:8);
        const size_t n=size_t(colon-op);
        Transition50 target;
        if(n==4&&!strncmp(op,"LOAD",4))target=Transition50::AsmLoad;
        else if(n==7&&!strncmp(op,"PREPARE",7))target=Transition50::AsmDebug;
        else if(n==6&&!strncmp(op,"LAUNCH",6))target=Transition50::AsmRun;
        else {
            webReply(400,"Invalid transition");
            return;
        }
        if(!basicActive()||!asm32.canLoad()||strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
            webReply(409,"BASIC transition or confirmation no longer valid");
            return;
        }
        requestTransition50(target);
        if(!transitionPending50){
            webReply(409,message);
            return;
        }
        editKind=-1;
        if(save50){
            captureTransition47=true;
            requestBasicSave47();
            webReply((basicSending||machineSaving52)?200:409,basicSending?"LIST started":message);
        }
        else {
            completeTransition50();
            webReply(!basicActive()&&asm32.matches()?200:409,message);
        }
        return;
    }
    const bool load51=colon-command==4&&!strncmp(command,"LOAD",4);
    const bool launch38=colon-command==6&&!strncmp(command,"LAUNCH",6);
    const bool prepare38=colon-command==7&&!strncmp(command,"PREPARE",7);
    if((basicActive()||protectedObject52())&&(load51||launch38||(prepare38&&(basicActive()||!(asm32.matches()&&loadedMapValid&&!ramUncertain32))))){
        if(!asm32.canLoad()){
            webReply(409,"Assemble source first");
            return;
        }
        requestTransition50(load51?Transition50::AsmLoad:launch38?Transition50::AsmRun:Transition50::AsmDebug);
        webReply(transitionPending50?202:409,transitionPending50?"Confirmation pending":message);
        return;
    }
    if(!basicActive()&&entryKnown&&!asm32.matches()&&(load51||launch38||prepare38)&&
    strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
        webReply(409,"Confirmation required: replace RAM program");
        return;
    }
    if(launch38||prepare38){
        if(!ready||basicSending||basicWaitTutor38||!asm32.canLoad()){
            webReply(409,"Source or CPU unavailable");
            return;
        }
        if(!mex_is_stopped()&&strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
            webReply(409,"Confirmation required: active CPU");
            return;
        }
        checkpointCancel19();
        bool ok=false;
        if(prepare38&&asm32.matches()&&loadedMapValid&&!ramUncertain32){
            if(!mex_is_stopped())mex_pause();
            ok=runCurrent32(false);
        }
        else ok=prepareAsm38(launch38);
        webReply(ok?200:409,ok?"OK":message);
        return;
    }
    if (!ready || !mex_is_stopped()) {
        webReply(409,"STOP / ROM required");
        return;
    }
    checkpointCancel19();
    bool ok=false;
    if (colon-command==4&&!strncmp(command,"LOAD",4)) {
        setView(ASM);
        ok=freeBuild(true,false);
    }
    else if (colon-command==5&&!strncmp(command,"DEBUG",5)) ok=runCurrent32(false);
    else if (colon-command==3&&!strncmp(command,"RUN",3)) ok=runCurrent32(true);
    else {
        webReply(400,"Unknown ASM action");
        return;
    }
    webReply(ok?200:409,ok?"OK":message);
}
void webLoadedSource33(){
    if (!ready || !powerOn || !mex_is_stopped() || !loadedMapValid || !loadedSource33) {
        webReply(409,"Source RAM non identifiee / RAM source unidentified");
        return;
    }
    String json;
    json.reserve(9000);
    json="{\"name\":";
    jsonText(json,programName);
    json+=",\"line\":";
    jsonNum(json,loadedPCLine33());
    json+=",\"entryLine\":";
    jsonNum(json,entryKnown?freeAddressLine(entryPC):0);
    json+=",\"source\":";
    jsonText(json,loadedSource33->text);
    json+='}';
    webReply(200,json.c_str());
}
void webSourceGet(){
    if(!ensureFreeEditor()){
        webReply(503,"Editor unavailable");
        return;
    }
    webReply(200,freeEditor->draft.text);
}
void webSourcePut(){
    if(!allowedWeb()||transitionPending50||captureReady47||tape46Busy()||basicSending){
        webReply(409,"TFT busy / POWER OFF");
        return;
    }
    String cmd=web.arg("plain");
    const char* text=cmd.c_str();
    if(strlen(text)!=cmd.length()||cmd.length()>8290){
        webReply(400,"Invalid source request");
        return;
    }
    if(!strncmp(text,"REPLACE54:",10)){
        uint32_t rev=0;
        char token[9]{
        };
        if(cmd.length()>=18)memcpy(token,text+10,8);
        if(cmd.length()<21||text[18]!='\n'||!StudioRC3::parseHex(token,8,rev)||rev!=asm32.revision||
        strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
            webReply(409,"ASM draft changed or explicit confirmation required");
            return;
        }
        const char* end=strchr(text+19,'\n');
        if(!end||end==text+19||end-text-19>=80){
            webReply(400,"Invalid ASM name");
            return;
        }
        char name[80]{
        };
        memcpy(name,text+19,size_t(end-text-19));
        if(!StudioDraft42::nameValid(name)||!importFree(end+1,name)){
            webReply(400,"Invalid ASM source");
            return;
        }
    }
    else if(!strncmp(text,"TAPE-SYNC:",10)){
        uint32_t rev=0;
        const char* end=nullptr;
        char token[9]={
        };
        if(cmd.length()>=18)memcpy(token,text+10,8);
        if(cmd.length()<21||text[18]!='\n'||!StudioRC3::parseHex(token,8,rev)||rev!=asm32.revision||view!=ASM||strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
            webReply(409,"TFT draft changed / explicit confirmation required");
            return;
        }
        end=strchr(text+19,'\n');
        if(!end||end==text+19||end-text-19>=80){
            webReply(400,"Invalid ASM name");
            return;
        }
        char name[80]={
        };
        memcpy(name,text+19,size_t(end-text-19));
        if(!StudioDraft42::nameValid(name)||!importFree(end+1,name)){
            webReply(400,"Invalid ASM source");
            return;
        }
    }
    else{
        if(cmd.length()>8200||strncmp(text,"REPLACE\n",8)){
            webReply(400,"Explicit REPLACE required; max 8192 source bytes");
            return;
        }
        if(freeEditor&&freeEditor->length()&&asm32.modified()&&asm32.revision!=1){
            webReply(409,"Unsaved ASM draft: use revision-bound REPLACE54");
            return;
        }
        if(!importFree(text+8,"Web.asm")){
            webReply(400,"Invalid ASM source");
            return;
        }
    }
    setView(ASM);
    notice(tr("Brouillon Web vers LCD ; RAM inchangee","Web -> LCD draft | RAM unchanged"));
    webReply(200,"OK");
}
void webLoadS19(bool enterDebug=true){
    if(basicSending||transitionPending50||captureReady47){
        webReply(409,"Transfer or confirmation protected");
        return;
    }
    if(basicActive()||protectedObject52()){
        if(!allowedWeb()||transitionPending50||captureReady47||tape46Busy()||
        strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
            webReply(409,"Program RAM protected: explicit transition required");
            return;
        }
        String body=web.arg("plain");
        if(body.length()>24576||strlen(body.c_str())!=body.length()){
            webReply(400,"S19 size / NUL");
            return;
        }
        if(!enterDebug&&(view!=ASM||!ensureFreeEditor())){
            webReply(409,"ASM unavailable");
            return;
        }
        if(!stageS1951(body.c_str(),"Web ASM / S19",enterDebug)){
            webReply(409,message);
            return;
        }
        requestTransition50(Transition50::S19Load);
        if(!transitionPending50){
            releaseS1951();
            webReply(409,message);
            return;
        }
        webReply(202,"Confirmation pending");
        return;
    }
    checkpointCancel19();
    if(!allowedWeb()||tape46Busy()||!ready||!srecData||!seen||(!enterDebug&&(view!=ASM||!ensureFreeEditor()))){
        webReply(409,"TFT busy / ROM / buffers unavailable");
        return;
    }
    String body=web.arg("plain");
    if(body.length()>24576||strlen(body.c_str())!=body.length()){
        webReply(400,"S19 size / NUL");
        return;
    }
    SRecordImage img{
    };
    const char* error=nullptr;
    asm32.assembled(false);
    if(!parseSRecord(body.c_str(),srecData,seen,0x8000-0x900,img,error)){
        webReply(400,error?error:"Invalid S19");
        return;
    }
    mex_pause();
    if(!loadObject52(srecData,seen,img.start-0x900u+img.size,img.entry)){
        webReply(409,"CPU load refused");
        return;
    }
    forgetRam32();
    ramUncertain32=false;
    entryKnown=true;
    entryAsmMap41=false;
    entryPC=img.entry;
    mem=entryPC&0xfffff0u;
    debugCompare=false;
    strcpy(programName,"Web ASM / S19");
    disFollow=true;
    doubleRow=-1;
    setView(enterDebug?DEBUG:ASM);
    notice(tr("S19 charge ; CPU arrete","S19 OK | CPU STOP"));
    webReply(200,"OK");
}
// A revision ties Web operations to the same visible listing; stale rows cannot open another file.
bool webFileIndex(const char* arg,unsigned& index,unsigned count=0) {
    const char* sep=strchr(arg,':');
    char rev[9]{
    };
    uint32_t r=0,i=0;
    if(!sep||sep==arg||sep-arg>8)return false;
    memcpy(rev,arg,sep-arg);
    if(!StudioRC3::parseHex(rev,8,r)||r!=fileRevision||!StudioRC3::parseHex(sep+1,1,i)||i>=(count?count:entryCount))return false;
    index=i;
    return true;
}
void webFile() {
    if(!powerOn||!SafeSD::mounted||!textBuffer||view!=FILES){
        webReply(409,"SD catalogue unavailable");
        return;
    }
    String ref=web.arg("ref");
    unsigned i=0;
    // Binary download uses rev:index:offset (hex); the old text preview remains unchanged.
    const char* first = strchr(ref.c_str(), ':');
    const char* second = first ? strchr(first + 1, ':') : nullptr;
    if (second) {
        char selection[24] = {
        }, path[FileBrowser7::PathSize];
        uint32_t offset = 0;
        size_t got = 0;
        if (!allowedWeb() || !sdGuard1322() || strlen(ref.c_str()) != ref.length() ||
        size_t(second-ref.c_str()) >= sizeof selection || !StudioRC3::parseHex(second+1, 8, offset)) {
            webReply(409,"STOP / stale or invalid binary request");
            return;
        }
        memcpy(selection, ref.c_str(), second-ref.c_str());
        if (!webFileIndex(selection,i) || entries[i].directory || !filePath(i,path) ||
        !SafeSD::readChunk143(path, entries[i].bytes, offset,
        reinterpret_cast<uint8_t*>(textBuffer), FileOps143::Chunk, got)) {
            webReply(409,"Binary read failed / stale selection / 2 MiB limit");
            return;
        }
        const char* hex = "0123456789abcdef";
        char* result = textBuffer + FileOps143::Chunk;
        for (size_t j=0; j<got; ++j) {
            const unsigned v = static_cast<unsigned char>(textBuffer[j]);
            result[2*j] = hex[v>>4];
            result[2*j+1] = hex[v&15];
        }
        result[got*2] = 0;
        webReply(200,result);
        return;
    }
    if(strlen(ref.c_str())!=ref.length()||!webFileIndex(ref.c_str(),i)||entries[i].directory){
        webReply(409,"Stale selection / directory");
        return;
    }
    char path[FileBrowser7::PathSize];
    size_t n=0;
    if(!filePath(i,path)||(FileBrowser7::kind(entries[i].name)==FileBrowser7::Other||FileBrowser7::kind(entries[i].name)==FileBrowser7::Bin)){
        webReply(400,"Text files only");
        return;
    }
    if(!SafeSD::readText(path,textBuffer,24577,n)||!FileBrowser7::printable(textBuffer,n)){
        webReply(404,"Read failed / ASCII / 24 KiB maximum");
        return;
    }
    webReply(200,textBuffer);
}
void webStudioAction(){
    String body=web.arg("plain");
    const char* c=body.c_str();
    if(!strncmp(c,"transition51:",13)){
        const char* choice=c+13;
        const char* sep=strchr(choice,':');
        uint32_t token=0;
        if(strlen(c)!=body.length()||!sep||!StudioRC3::parseHex(sep+1,8,token)||strlen(sep+1)!=8||
        token!=transitionToken51||!transitionPending50||editKind!=EDIT_RETURN_TUTOR40||
        !powerOn||!transitionContext52()||pressed||menu||slide||calibrating||basicSending||basicWaitTutor38||tape46Busy()||
        strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
            webReply(409,"Transition no longer valid");
            return;
        }
        const size_t n=size_t(sep-choice);
        if(n==6&&!strncmp(choice,"cancel",6)){
            cancelTransition50();
            webReply(200,"Cancelled");
            return;
        }
        if(n==4&&!strncmp(choice,"save",4)){
            tapTutorTransition47(400,220);
            webReply((basicSending||machineSaving52)?200:409,basicSending?"LIST started":message);
            return;
        }
        if(n==7&&!strncmp(choice,"discard",7)){
            const auto target=transition50;
            tapTutorTransition47(400,285);
            const bool newTarget=target==Transition50::AsmLoad||target==Transition50::AsmDebug||target==Transition50::AsmRun||target==Transition50::BasicLoad||target==Transition50::BasicRun||target==Transition50::Workshop||target==Transition50::S19Load||target==Transition50::BasicNew||target==Transition50::Replay||target==Transition50::Checkpoint;
            webReply(!newTarget||transitionOutcome51?200:409,message);
            return;
        }
        webReply(400,"Invalid transition choice");
        return;
    }
    if(!allowedWeb()){
        webReply(409,"TFT busy / POWER OFF");
        return;
    }
    if(basicSending&&basicPhase32==BasicPhase32::Capture47&&strcmp(c,"term-abort")&&strcmp(c,"stop")){
        webReply(409,"BASIC LIST capture active: wait or interrupt");
        return;
    }
    if(k46&&view==TAPE&&(k46->capturedBasic47||machineSaving52)&&strncmp(c,"k46:",4)&&strncmp(c,"nav:",4)){
        webReply(409,"Finish BASIC recording or leave cassette first");
        return;
    }
    if(!strncmp(c,"checkpoint19:",13)){
        checkpointAction19(body);
        return;
    }
    checkpointCancel19();// Any competing UI command aborts an in-flight PC checkpoint.
    if(!strncmp(c,"port2-file19:",13)){
        port2File19(body);
        return;
    }
    if(body.length()>96||strlen(c)!=body.length()){
        webReply(400,"Invalid action");
        return;
    }
    uint32_t v=0;
    bool ok=false;

    if(tape46Busy()&&strncmp(c,"k46:",4)&&strncmp(c,"nav:",4)){
        webReply(409,"Cassette active: STOP first");
        return;
    }
    // compare and write within the existing CPU/UI transaction.
    if(!strncmp(c,"cas68:",6)){
        uint32_t expected=0,actual=0,addr=0,newValue=0;
        char old[9]={
        };
        if(strlen(c)<17||c[14]!=':'||!ready||!mex_is_stopped()||basicActive()||transitionPending50||basicSending){
            webReply(409,"Edit context changed");
            return;
        }
        memcpy(old,c+6,8);
        if(!StudioRC3::parseHex(old,8,expected)){
            webReply(400,"Invalid expected value");
            return;
        }
        const char* inner=c+15;
        const bool reg=!strncmp(inner,"reg:",4),memPoke=!strncmp(inner,"mem-poke:",9),poke=!strncmp(inner,"poke:",5);
        if(!reg&&!memPoke&&!poke){
            webReply(400,"Invalid compare action");
            return;
        }
        const char* begin=inner+(reg?4:memPoke?9:5);
        const char* sep=strchr(begin,':');
        char id[7]={
        };
        if(!sep||sep==begin||sep-begin>6){
            webReply(400,"Invalid edit address");
            return;
        }
        memcpy(id,begin,sep-begin);
        if(!StudioRC3::parseHex(id,6,addr)){
            webReply(400,"Invalid edit address");
            return;
        }
        unsigned n=1;
        const char* value=sep+1;
        if(memPoke){
            if(strlen(value)<3||value[1]!=':'||(value[0]!='1'&&value[0]!='2'&&value[0]!='4')){
                webReply(400,"Invalid edit width");
                return;
            }
            n=unsigned(value[0]-'0');
            value+=2;
        }
        if(!StudioRC3::parseHex(value,reg?8:n*2,newValue)){
            webReply(400,"Invalid edit value");
            return;
        }
        if(reg){
            if(view!=DEBUG||addr>=20){
                webReply(409,"Register context changed");
                return;
            }
            actual=mex_reg(MexRegister(addr));
        }
        else{
            if((memPoke&&(view!=MEM||n!=memExplorer.width||addr<mem||addr-mem+n>memExplorer.pageBytes()||!memoryWritable(addr,n)))||(poke&&(view!=DEBUG||addr<8||addr<mem||addr-mem>=64||!mex_ram_range(addr,1)))){
                webReply(409,"Memory context changed");
                return;
            }
            for(unsigned j=0;j<n;++j)actual=(actual<<8)|uint32_t(mex_peek(addr+j));
        }
        if(actual!=expected){
            webReply(409,"Value changed: refresh before editing");
            return;
        }
        c=inner;
    }
    if(basicActive()&&(!strncmp(c,"poke:",5)||!strncmp(c,"reg:",4)||!strncmp(c,"flag:",5)||!strcmp(c,"entry")||!strncmp(c,"entry-set:",10))){
        protectBasic49();
        webReply(409,message);
        return;
    }
    int memResult=webMemoryAction(c);
    if(memResult>=0){
        dirty=true;
        webReply(memResult?200:409,memResult?"OK":"Memory action refused: STOP / RAM / range / command");
        return;
    }

    if(!strncmp(c,"nav:",4)){
        const char* id=c+4;
        if(strlen(id)==1&&*id>='0'&&*id<='9')v=unsigned(*id-'0');
        else if(strlen(id)==2&&id[0]=='1'&&id[1]>='0'&&id[1]<='9')v=10u+unsigned(id[1]-'0');
        else {
            webReply(400,"Invalid page");
            return;
        }
        if(v>=COUNT){
            webReply(400,"Invalid page");
            return;
        }
        if(tape46Busy()||basicSending){
            webReply(409,"Finish or cancel transfer before navigation");
            return;
        }
        if(v==TERM&&basicActive()){
            webReply(409,"BASIC active: use explicit TUTOR transition");
            return;
        }
        if(v==LEARN)learnHome47();
        else setView(View(v));
        if(view==FILES)listFiles();
        ok=view==View(v);
    }
    else if(!strncmp(c,"work48:select:",14)&&view==LEARN&&StudioRC3::parseHex(c+14,2,v)&&v<studioExampleCount){
        openWork47(0,v);
        ok=true;
    }
    else if(view==LEARN&&learnPage47==2&&workKind47==0&&!strncmp(c,"work48:",7)){
        const char* op=c+7;
        const char* id=strchr(op,':');
        if(!id||!StudioRC3::parseHex(id+1,2,v)||v!=workIndex47){
            webReply(409,"Lesson selection changed");
            return;
        }
        const bool confirmed=!strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed");
        if(!strncmp(op,"prepare:",8)&&confirmed){
            if(basicActive()||protectedObject52())ok=workRequest51();
            else ok=workPrepare47(true);
            if(ok&&transitionPending50&&transitionMachine52){
                webReply(202,"Confirmation pending");
                return;
            }
        }
        else if(!strncmp(op,"step:",5))ok=workStep47();
        else if(!strncmp(op,"replay:",7)&&confirmed)ok=workReplay47();
        else if(!strncmp(op,"check:",6))ok=workCheck47();
        webReply(ok?200:409,ok?"OK":workResult47[0]?workResult47:"Explicit lesson action required");
        return;
    }
    else if(!strcmp(c,"basic48:terminal")&&!basicSending){
        setView(TERM);
        ok=true;
    }
    else if(!strcmp(c,"tutor48:save")&&basicActive()&&!tape46Busy()&&!basicSending&&!strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
        requestTransition50(Transition50::Tutor);
        if(!transitionPending50){
            webReply(409,message);
            return;
        }
        editKind=-1;
        captureTransition47=true;
        requestBasicSave47();
        ok=basicSending;
        webReply(ok?200:409,ok?"OK":message);
        return;
    }
    else if(!strcmp(c,"tutor48:discard")&&basicActive()&&!tape46Busy()&&!basicSending&&!strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
        setView(TERM);
        resetTutor(true);
        ok=true;
    }
    else if(!strcmp(c,"tutor-asm42")){
        if(ensureFreeEditor()){
            selectAsmProfile42(1);
            ok=openTutorAsm42();
        }
    }
    else if(!strcmp(c,"modern-asm42")){
        if(ensureFreeEditor()){
            selectAsmProfile42(0);
            setView(ASM);
            ok=true;
        }
    }
    else if(!strcmp(c,"tutor-profile42")){
        if(ensureFreeEditor()){
            selectAsmProfile42(1);
            setView(PROCESS42);
            ok=true;
        }
    }
    else if(view==LEARN&&!strcmp(c,"lesson-prev17")){
        lessonMove17(-1);
        ok=true;
    }
    else if(view==LEARN&&!strcmp(c,"lesson-next17")){
        lessonMove17(1);
        ok=true;
    }
    else if(view==DEBUG&&!strcmp(c,"atlas-pc45"))ok=atlasCurrent45();
    else if(view==KNOWLEDGE&&!strncmp(c,"atlas-open44:",13)&&StudioRC3::parseHex(c+13,2,v)&&v<atlasCount44&&!strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
        ok=atlasOpen44(v);
    }
    else if(view==LEARN&&!strncmp(c,"lesson-open17:",14)&&StudioRC3::parseHex(c+14,2,v)&&v==lesson17&&strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")==0){
        ok=studioOpenExample(v);
    }
    else if(view==LEARN&&!strcmp(c,"lesson-check17")){
        academyCheck136(int(lesson17));
        webReply(200,academyResult136);
        return;
    }
    else if(view==DEBUG&&!strcmp(c,"checkpoint-save17")){
        ok=checkpointSave17();
    }
    else if(view==DEBUG&&!strcmp(c,"checkpoint-restore17")&&!strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
        if(basicActive()||protectedObject52())ok=checkpointRequest51();
        else ok=checkpointRestore17(true);
        if(ok&&transitionPending50){
            webReply(202,"Confirmation pending");
            return;
        }
    }
    else if(view==SETTINGS&&!strncmp(c,"k46:volume:",11)&&strlen(c)==13&&StudioRC3::parseHex(c+11,2,v)&&v<=100){
        TapeAudio9::volume=v;
        ok=true;
    }
    else if(view==SETTINGS&&!strcmp(c,"autosave-toggle17")){
        autosaveToggle18();
        ok=true;
    }
    else if(view==SETTINGS&&!strncmp(c,"settings18:",11)&&strlen(c)==12&&c[11]>='0'&&c[11]<='4'){
        settingsPage18=unsigned(c[11]-'0');
        ok=true;
    }
    else if(view==SETTINGS&&!strcmp(c,"swipe18")){
        pageGestures18=!pageGestures18;
        ok=true;
    }
    else if(view==SETTINGS&&!strcmp(c,"refresh18")){
        cycleRefresh18();
        ok=true;
    }
    else if((view==MAINTENANCE||view==DIAG)&&!strcmp(c,"lcd-mark18")){
        markLcd18();
        ok=true;
    }
    else if(view==TERM&&!strcmp(c,"term-first18")){
        termOffset=int(termScrollMax18());
        ok=true;
    }
    else if(view==TERM&&!strcmp(c,"term-last18")){
        termOffset=0;
        ok=true;
    }
    else if(view==FILES&&!strcmp(c,"tree-first18")&&SafeSD::mounted&&!fileMode1321){
        scrollTree16(-int(fileTreeTop16));
        ok=true;
    }
    else if(view==FILES&&!strcmp(c,"tree-last18")&&SafeSD::mounted&&!fileMode1321){
        scrollTree16(int(fileTreeTotal16));
        ok=true;
    }
    else if(view==FILES&&!strncmp(c,"filter18:",9)&&strlen(c)==10&&c[9]>='0'&&c[9]<='5'&&SafeSD::mounted&&!fileMode1321){
        fileFilter16=unsigned(c[9]-'0');
        fileSkip=0;
        listFiles(false);
        ok=true;
    }

    else if(!strncmp(c,"port2:",6)) {
        if (strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed") || view!=TERM || !ready || basicSending) {
            webReply(409,"Port 2: terminal / explicit action required");
            return;
        }
        if (!strcmp(c,"port2:close")) {
            port2Close15();
            webReply(200,"OK");
            return;
        }
        if (!strcmp(c,"port2:open")) {
            if (!port2Active15) {
                mex_host_attach(1);
                port2Active15=true;
            }
            port2At15=millis();
            webReply(200,"OK");
            return;
        }
        if (!port2Active15 || uint32_t(millis()-port2At15)>30000u) {
            port2Close15();
            webReply(409,"Port 2 disconnected");
            return;
        }
        port2At15=millis();
        if (!strcmp(c,"port2:cancel19")) {
            port2Cancel19("cancelled");
            webReply(200,"OK");
            return;
        }
        if (!strcmp(c,"port2:read")) {
            char hex[513];
            const char* digits="0123456789ABCDEF";
            unsigned n=0;
            while(n<256) {
                const int b=mex_host_receive();
                if(b<0)break;
                hex[n*2]=digits[(unsigned(b)>>4)&15];
                hex[n*2+1]=digits[unsigned(b)&15];
                ++n;
            }
            hex[n*2]=0;
            webReply(200,hex);
            return;
        }
        if (!strncmp(c,"port2:send:",11) && StudioRC3::parseHex(c+11,2,v) && strlen(c+11)==2 && v<256 && !mex_is_stopped() && !port2Queue19) {
            const bool sent=mex_host_send(v);
            webReply(sent?200:409,sent?"OK":"ACIA2 RX busy; byte not sent");
            return;
        }
        webReply(409,"Port 2 invalid command / CPU STOP");
        return;
    }
    else if(view==DEBUG&&!strcmp(c,"k46:machine-save")){
        openTutorTape461(true);
        ok=view==TAPE;
    }
    else if(view==TERM&&(!strcmp(c,"k46:tutor-save")||!strcmp(c,"k46:tutor-load"))){
        openTutorTape461(!strcmp(c,"k46:tutor-save"));
        ok=view==TAPE;
    }
    else if((view==ASM||view==BASIC)&&(!strcmp(c,"k46:open")||!strcmp(c,"k46:save"))){
        openTape46(view==BASIC,c[4]=='s');
        ok=view==TAPE;
    }
    else if(view==TAPE&&!strncmp(c,"k46:",4)){
        const char* cmd=c+4;
        if(tape46Ensure()){
            auto& t=*k46;
            if(!strcmp(cmd,"stop")){
                ok=tape46CommandKey(3);
            }
            else if(!strcmp(cmd,"pause"))ok=tape46CommandKey(4);
            else if(!strncmp(cmd,"volume:",7)&&strlen(cmd+7)==2&&StudioRC3::parseHex(cmd+7,2,v)&&v<=100){
                TapeAudio9::volume=v;
                ok=true;
            }
            else if(!tape46Busy()&&!TapeAudio9::playing){
                if(!strncmp(cmd,"bank:",5)&&strlen(cmd+5)==1&&StudioRC3::parseHex(cmd+5,1,v)&&v<=K46::Count)ok=tape46SelectCassette(v);
                else if(!strncmp(cmd,"face:",5)&&strlen(cmd+5)==1&&StudioRC3::parseHex(cmd+5,1,v)&&v<=2)ok=tape46ChangeFace(v);
                else if(!strncmp(cmd,"filter:",7)&&strlen(cmd+7)==1&&StudioRC3::parseHex(cmd+7,1,v)&&v<=3){
                    t.filter=v;
                    t.page=0;
                    ok=tape46Refresh();
                }
                else if(!t.capturedBasic47&&!strncmp(cmd,"type:",5)&&strlen(cmd+5)==1&&StudioRC3::parseHex(cmd+5,1,v)&&v<=2){
                    t.recType=v;
                    t.confirmOp=0;
                    ok=true;
                }
                else if(!strncmp(cmd,"row:",4)&&strlen(cmd+4)==1&&StudioRC3::parseHex(cmd+4,1,v)&&v<K46::Rows)ok=tape46SelectRow(v);
                else if(!t.capturedBasic47&&!strcmp(cmd,"range-auto")){
                    t.manualRange=false;
                    t.confirmOp=0;
                    t.recType=2;
                    t.dialog=0;
                    ok=true;
                }
                else if(!t.capturedBasic47&&!strncmp(cmd,"range:",6)&&strlen(cmd+6)==14&&cmd[10]==':'&&cmd[15]==':'){
                    char first[5]={
                    },last[5]={
                    };
                    memcpy(first,cmd+6,4);
                    memcpy(last,cmd+11,4);
                    uint32_t aa=0,bb=0,cc=0;
                    if(K46::number(first,4,16,aa)&&K46::number(last,4,16,bb)&&K46::number(cmd+16,4,16,cc))ok=tape46SetRange(aa,bb,cc);
                }
                else if(!strcmp(cmd,"protect"))ok=tape46ToggleProtect461();
                else if(!strncmp(cmd,"name:",5))ok=tape46SetName461(cmd+5);
                else if(!strcmp(cmd,"first"))ok=tape46Page(0);
                else if(!strcmp(cmd,"prev"))ok=tape46Page(-1);
                else if(!strcmp(cmd,"next"))ok=tape46Page(1);
                else if(!strcmp(cmd,"speed")){
                    t.fast=!t.fast;
                    t.confirmOp=0;
                    ok=true;
                }
                else if(!strcmp(cmd,"refresh"))ok=tape46Refresh();
                else if(!strncmp(cmd,"label:",6))ok=tape46Rename(cmd+6);
                else if(!strcmp(cmd,"rec"))ok=tape46CommandKey(0);
                else if(!strcmp(cmd,"rew"))ok=tape46CommandKey(1);
                else if(!strcmp(cmd,"ff"))ok=tape46CommandKey(2);
                else if(!strcmp(cmd,"play"))ok=tape46CommandKey(5);
            }
        }
    }
    else if(view==TAPE&&!tape46Busy()&&!strncmp(c,"tape-slot:",10)&&StudioRC3::parseHex(c+10,1,v)&&v<4){
        tapeChoose37(v);
        ok=true;
    }
    else if(view==TAPE&&!strcmp(c,"tape-face:0"))ok=tapeFaceSelect45(0);
    else if(view==TAPE&&!strcmp(c,"tape-face:1"))ok=tapeFaceSelect45(1);
    else if(view==TAPE&&!strcmp(c,"tape-face:2"))ok=tapeFaceSelect45(2);
    else if(view==TAPE&&(!strcmp(c,"tape-scan")||!strcmp(c,"tape-first44"))){
        ok=tapeFaceSelect45(tapeFace45);
    }
    else if(view==TAPE&&!strcmp(c,"tape-prev45"))ok=tapePrevious45();
    else if(view==TAPE&&!strcmp(c,"tape-next44")&&tapeMore44){
        unsigned old=tapePage44;
        tapePage44=tapeNext44;
        ok=tapeScan135();
        if(!ok)tapePage44=old;
    }
    else if(view==TAPE&&(!strncmp(c,"tape-save-confirmed:",20)||!strncmp(c,"tape-load-confirmed:",20))) {
        // Bind confirmation to the selected slot and current BASIC draft revision.
        const char* arg=c+20;
        uint32_t revision=0;
        uint32_t generation=0;
        char revText[9]{
        };
        const bool extended=strlen(arg)==19 && arg[10]==':';
        if(extended) memcpy(revText,arg+2,8);
        const bool bound=extended&&StudioRC3::parseHex(arg+11,8,generation)&&generation==tapeGeneration45;
        if(strlen(arg)>=3&&arg[0]>='0'&&arg[0]<='3'&&arg[1]==':'&&
        unsigned(arg[0]-'0')==tapeSlot9&&(bound||(!extended&&!tapeFace45))&&
        StudioRC3::parseHex(extended?revText:arg+2,8,revision)&&revision==basicDraft.revision) {
            tapeConfirm9=0;
            ok=c[5]=='s'?tapeSave9():tapeLoad9();
        }
    }
    else if(view==TAPE&&!strncmp(c,"tape-seek:",10)&&StudioRC3::parseHex(c+10,2,v)&&v<100)ok=tapeSeek15(v);
    else if(view==TAPE&&!strcmp(c,"tape-verify"))ok=tapeVerify16();
    else if(view==TAPE&&!strcmp(c,"tape-play"))ok=tapePlay9();
    else if(view==TAPE&&!strcmp(c,"tape-stop")){
        TapeAudio9::stop();
        ok=true;
    }
    else if(view==TAPE&&!strcmp(c,"tape-volume-up")){
        TapeAudio9::volume=min(100u,TapeAudio9::volume+10);
        ok=true;
    }
    else if(view==TAPE&&!strcmp(c,"tape-volume-down")){
        TapeAudio9::volume=TapeAudio9::volume>=10?TapeAudio9::volume-10:0;
        ok=true;
    }
    else if(view==TAPE&&!strcmp(c,"tape-files")){
        setView(FILES);
        fileRoot(3);
        ok=true;
    }
    else if(!strncmp(c,"sd-recover28:",13)&&(view==ASM||view==BASIC)) {
        if(strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
            webReply(403,"Explicit same-origin file action required");
            return;
        }
        const char* q=c+13;
        const char* sep=strchr(q,'|');
        if(sep&&size_t(sep-q)<FileBrowser7::PathSize){
            char folder[FileBrowser7::PathSize]={
            };
            memcpy(folder,q,size_t(sep-q));
            const char* root=view==BASIC?"/MEX68K/basic":"/MEX68K/asm";
            if(!strcmp(folder,root)||!strcmp(folder,fileFolder))ok=saveDraft1322(view==BASIC,sep+1,folder,true);
        }
        webReply(ok?200:409,ok?"OK":message);
        return;
    }
    else if(!strncmp(c,"sd-save-folder26:",17)&&(view==ASM||view==BASIC)&&!strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
        const char* q=c+17;
        const char* sep=strchr(q,'|');
        if(sep&&size_t(sep-q)<FileBrowser7::PathSize){
            char folder[FileBrowser7::PathSize]={
            };
            memcpy(folder,q,size_t(sep-q));
            if(!strcmp(folder,fileFolder))ok=saveDraft1322(view==BASIC,sep+1,folder);
        }
        webReply(ok?200:409,ok?"OK":message);
        return;
    }
    else if(!strncmp(c,"sd-save-as:",11)&&(view==ASM||view==BASIC)) {
        ok=saveDraft1322(view==BASIC,c+11);
        webReply(ok?200:409,ok?"OK":message);
        return;
    }
    else if(!strcmp(c,"sd-export-confirmed")&&(view==ASM||view==BASIC))ok=exportSd91(view==BASIC);
    else if(view==BASIC&&!strncmp(c,"basic-sd30:",11)) {
        const char* q=c+11;
        if(basicSending||strlen(q)<11||q[8]!='|'||strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
            webReply(409,"BASIC SD: explicit confirmation required");
            return;
        }
        char revision[9]{
        };
        memcpy(revision,q,8);
        if(!StudioRC3::parseHex(revision,8,v)||v!=basicDraft.revision){
            webReply(409,"BASIC revision changed");
            return;
        }
        const char* sep=strchr(q+9,'|');
        if(!sep||size_t(sep-(q+9))>=FileBrowser7::PathSize){
            webReply(400,"Invalid folder/name");
            return;
        }
        char folder[FileBrowser7::PathSize]{
        };
        memcpy(folder,q+9,size_t(sep-(q+9)));
        if(strcmp(folder,"/MEX68K/basic")&&strcmp(folder,fileFolder)){
            webReply(409,"SD folder changed; select again");
            return;
        }
        ok=saveDraft1322(true,sep+1,folder);
        webReply(ok?200:409,ok?"OK":message);
        return;
    }
    else if(view==BASIC&&!strncmp(c,"basic-load32:",13)) {
        if(!StudioRC3::parseHex(c+13,8,v)||v!=basicDraft.revision||strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
            webReply(409,"BASIC revision/confirmation required");
            return;
        }
        ok=basicAction51(Transition50::BasicLoad,true);
        webReply(ok?(transitionPending50?202:200):409,transitionPending50?"Confirmation pending":message);
        return;
    }
    else if(view==BASIC&&!strncmp(c,"basic-execute38:",16)){
        if(!StudioRC3::parseHex(c+16,8,v)||v!=basicDraft.revision){
            webReply(409,"BASIC revision changed");
            return;
        }
        const bool confirmed=!strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed");
        if(basicActive()&&!confirmed){
            webReply(409,"BASIC transition requires confirmation");
            return;
        }
        ok=basicAction51(Transition50::BasicRun,confirmed);
        webReply(ok?(transitionPending50?202:200):409,transitionPending50?"Confirmation pending":message);
        return;
    }
    else if(view==BASIC&&!strcmp(c,"basic-run32"))ok=basicRun32();
    else if(view==BASIC&&(!strncmp(c,"basic-save30:",13)||!strncmp(c,"basic-send30:",13))) {
        if(basicSending||!StudioRC3::parseHex(c+13,8,v)||v!=basicDraft.revision){
            webReply(409,"BASIC revision changed or editor busy");
            return;
        }
        ok=!strncmp(c,"basic-save30:",13)?basicSave():basicAction51(Transition50::BasicLoad,true);
        webReply(ok?200:409,ok?"OK":message);
        return;
    }
    else if(view==BASIC&&!basicSending&&!strncmp(c,"basic-replace55:",16)){
        const char* token=c+16;
        uint32_t rev=0;
        if(strlen(token)<10||token[8]!=':'||strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
            webReply(409,"BASIC replacement confirmation required");
            return;
        }
        char hexRev[9]{
        };
        memcpy(hexRev,token,8);
        if(!StudioRC3::parseHex(hexRev,8,rev)||rev!=basicDraft.revision){
            webReply(409,"BASIC draft changed");
            return;
        }
        const char* op=token+9;
        if(!strcmp(op,"new")){
            basicNew();
            ok=true;
        }
        else if(!strcmp(op,"open"))ok=basicLoad();
        else if(!strcmp(op,"legacy"))ok=basicLoadLegacy30();
        else if(!strncmp(op,"example:",8)&&strlen(op)==9&&op[8]>='0'&&unsigned(op[8]-'0')<Basic8::ExampleCount){
            example8=unsigned(op[8]-'0');
            ok=basicExample();
        }
        else {
            webReply(400,"Unknown BASIC replacement");
            return;
        }
        webReply(ok?200:409,ok?"OK":message);
        return;
    }
    else if(view==BASIC&&basicDirty55()&&(!strcmp(c,"basic-legacy30")||!strcmp(c,"basic-open")||!strcmp(c,"basic-example")||!strcmp(c,"basic-new")||!strncmp(c,"basic-example30:",16))){
        webReply(409,"Unsaved BASIC draft: use revision-bound basic-replace55");
        return;
    }
    else if(view==BASIC&&!basicSending&&!strcmp(c,"basic-legacy30"))ok=basicLoadLegacy30();
    else if(view==BASIC&&!basicSending&&!strncmp(c,"basic-example30:",16)&&strlen(c)==17&&c[16]>='0'&&unsigned(c[16]-'0')<Basic8::ExampleCount){
        example8=unsigned(c[16]-'0');
        ok=basicExample();
    }
    else if(!strcmp(c,"basic-transfer"))ok=basicAction51(Transition50::BasicLoad,true);
    else if(!strcmp(c,"basic-save")&&view==BASIC)ok=basicSave();
    else if(!strcmp(c,"basic-open")&&view==BASIC&&!basicSending)ok=basicLoad();
    else if(!strcmp(c,"basic-example")&&view==BASIC&&!basicSending){
        ok=basicExample();
    }
    else if(!strcmp(c,"basic-new")&&view==BASIC&&!basicSending){
        basicNew();
        ok=true;
    }
    else if(!strcmp(c,"term-mode")&&view==TERM){
        toggleTermMode31();
        ok=!basicActive();
    }
    else if(!strncmp(c,"term-ctrl31:",12)&&view==TERM){
        if(strlen(c)==13&&c[12]>='0'&&c[12]<'0'+int(Vintage31::ControlCount))ok=termControl31(unsigned(c[12]-'0'));
    }
    else if(!strcmp(c,"term-abort")&&view==TERM){
        if(basicActive())ok=interruptBasic40();
        else{
            basicCancel("BASIC transfer cancelled");
            ok=sendText("\x18");
        }
    }
    else if(!strcmp(c,"asm-native")){
        ok=freeBuild(false);
        webReply(ok?200:409,message);
        return;
    }
    else if(!strcmp(c,"asm-load")&&view==ASM&&ready&&mex_is_stopped()){
        if(basicActive()||protectedObject52()){
            if(freeBuild(false,false))requestTransition50(Transition50::AsmLoad);
            webReply(transitionPending50?202:409,transitionPending50?"Confirmation pending":message);
            return;
        }
        ok=freeBuild(true,false);
    }
    else if(!strcmp(c,"asm-debug23")&&view==ASM&&ready&&mex_is_stopped()){
        ok=runCurrent32(false);
    }
    else if(!strcmp(c,"asm-run32")&&view==ASM){
        ok=runCurrent32(true);
    }
    else if(!strncmp(c,"asm-replace56:",14)){
        const char* q=c+14;
        if(strlen(q)<11||q[8]!=':'||strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
            webReply(409,"ASM replacement confirmation required");
            return;
        }
        char rev[9]{
        };
        memcpy(rev,q,8);
        uint32_t expected=0;
        if(!StudioRC3::parseHex(rev,8,expected)||expected!=asm32.revision){
            webReply(409,"ASM draft changed");
            return;
        }
        const char* op=q+9;
        if(!strncmp(op,"slot:",5)&&strlen(op)==6&&StudioRC3::parseHex(op+5,1,v)&&v<8)ok=studioOpenSlot(v);
        else if(!strncmp(op,"example:",8)&&strlen(op)==10&&StudioRC3::parseHex(op+8,2,v)&&v<studioExampleCount)ok=studioOpenExample(v);
        else if(!strncmp(op,"builtin:",8)&&strlen(op)==10&&StudioRC3::parseHex(op+8,2,v)&&v<studioExampleCount)ok=studioOpenExample(v,true);
        else {
            webReply(400,"Unknown ASM replacement");
            return;
        }
        webReply(ok?200:409,ok?"OK":message);
        return;
    }
    else if(!strncmp(c,"slot-open:",10)&&StudioRC3::parseHex(c+10,1,v)&&v<8){
        if(freeEditor&&freeEditor->length()&&asm32.modified()){
            webReply(409,"Unsaved ASM draft: use asm-replace56");
            return;
        }
        ok=studioOpenSlot(v);
    }
    else if(!strncmp(c,"slot-save:",10)&&StudioRC3::parseHex(c+10,1,v)&&v<8&&ensureFreeEditor()){
        ok=studioSaveSlot(v,freeEditor->draft.name);
    }
    else if(!strncmp(c,"slot-delete-confirmed:",22)&&StudioRC3::parseHex(c+22,1,v)&&v<8){
        ok=studioDeleteSlot(v);
    }
    else if(!strncmp(c,"slot-copy:",10)&&strlen(c+10)==3&&c[11]==':'&&c[10]>='0'&&c[10]<='7'&&c[12]>='0'&&c[12]<='7'){
        ok=studioCopySlot(c[10]-'0',c[12]-'0');
    }
    else if(!strncmp(c,"slot-rename:",12)&&strlen(c)>=15&&c[12]>='0'&&c[12]<='7'&&c[13]==':'){
        ok=studioRenameSlot(c[12]-'0',c+14);
    }
    else if(!strcmp(c,"lang")){
        en=!en;
        saveSetting();
        ok=true;
    }
    else if(!strncmp(c,"cat:",4)&&StudioRC3::parseHex(c+4,1,v)&&v<5){
        setView(FILES);
        fileRoot(v);
        ok=true;
    }
    else if(!strncmp(c,"files-sort:",11)&&view==FILES&&strlen(c)==12&&c[11]>='0'&&c[11]<='2'){
        fileSetSort132(unsigned(c[11]-'0'));
        ok=true;
    }
    else if(!strncmp(c,"files-mode:",11)&&view==FILES&&strlen(c)==12&&c[11]>='0'&&c[11]<='3'){
        fileModeGo1321(unsigned(c[11]-'0'));
        ok=true;
    }
    else if(!strncmp(c,"files-fav:",10)&&view==FILES){
        unsigned i;
        if(webFileIndex(c+10,i))ok=fileFavorite1321(i);
    }
    else if(!strncmp(c,"files-search:",13)&&view==FILES){
        ok=fileSearch1321(c+13);
    }
    else if(!strcmp(c,"files-next")&&view==FILES){
        filePage(true);
        ok=true;
    }
    else if(!strcmp(c,"files-prev")&&view==FILES){
        filePage(false);
        ok=true;
    }
    else if(!strcmp(c,"files-filter16")&&view==FILES){
        cycleFileFilter16();
        ok=true;
    }
    else if(!strcmp(c,"files-mount16")&&view==FILES)ok=toggleSD16();
    else if(!strcmp(c,"files-tree-prev16")&&view==FILES){
        scrollTree16(-3);
        ok=true;
    }
    else if(!strcmp(c,"files-tree-next16")&&view==FILES){
        scrollTree16(3);
        ok=true;
    }
    else if(!strcmp(c,"files-rom16")&&view==FILES){
        editorPicker38=0;
        fileMode1321=0;
        fileSkip=0;
        fileCategory=4;
        fileFilter16=0;
        snprintf(fileFolder,sizeof fileFolder,"/MEX68K/rom");
        listFiles();
        ok=true;
    }
    else if(!strcmp(c,"files-refresh")&&view==FILES){
        listFiles();
        ok=true;
    }
    else if(!strcmp(c,"files-parent")&&view==FILES){
        fileParent();
        ok=true;
    }
    else if(!strncmp(c,"files-tree:",11)&&view==FILES){
        unsigned i;
        if(fileTreeCount&&webFileIndex(c+11,i,fileTreeCount)){
            fileTreeGo(i);
            ok=true;
        }
    }
    else if(!strncmp(c,"files-enter:",12)&&view==FILES){
        unsigned i;
        if(webFileIndex(c+12,i))ok=fileEnter(i);
    }
    else if(!strncmp(c,"file143:",8)&&view==FILES) {
        // Custom header forces a browser cross-origin request to preflight; no CORS is enabled.
        if (strcmp(web.header("X-MEX-File-Action").c_str(), "confirmed")) {
            webReply(403,"Explicit same-origin file action required");
            return;
        }
        // Exact operation + revision + name. No implicit replace or directory mutation.
        const char op = c[8];
        if (body.length()>10 && (op=='c'||op=='v'||op=='r'||op=='d') && c[9]==':') {
            const char* sep = strchr(c+10,'|');
            unsigned i=0;
            if (sep && sep-(c+10)<24) {
                char ref[24] = {
                };
                memcpy(ref,c+10,sep-(c+10));
                if (webFileIndex(ref,i)) {
                    ok=fileAction143(i,op,sep+1);
                    webReply(ok?200:409,ok?"OK":message);
                    return;
                }
            }
        }
    }
    else if(!strncmp(c,"mkdir26:",8)&&view==FILES&&!strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
        const char* q=c+8;
        if(strlen(q)>9&&q[8]==':'){
            char rev[9]={
            };
            memcpy(rev,q,8);
            uint32_t revision=0;
            if(StudioRC3::parseHex(rev,8,revision))ok=makeFolder26(q+9,revision);
        }
        webReply(ok?200:409,message);
        return;
    }
    else if(!strcmp(c,"files-info24")&&view==FILES){
        ok=fileInfo24();
        webReply(ok?200:409,message);
        return;
    }
    else if(!strncmp(c,"files-copy:",11)&&view==FILES){
        const char* sep=strchr(c+11,'|');
        unsigned i=0;
        if(sep && sep-(c+11)<24){
            char ref[24]{
            };
            memcpy(ref,c+11,sep-(c+11));
            if(webFileIndex(ref,i)){
                ok=copyFile1322(i,sep+1);
                webReply(ok?200:409,ok?"OK":message);
                return;
            }
        }
    }
    else if((!strncmp(c,"files-open:",11)||!strncmp(c,"files-open56:",13))&&view==FILES){
        const bool revisionBound=!strncmp(c,"files-open56:",13);
        const char* ref=c+11;
        if(revisionBound){
            const char* q=c+13;
            if(strlen(q)<20||q[8]!=':'||q[17]!=':'||strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
                webReply(409,"Explicit file replacement confirmation required");
                return;
            }
            char ar[9]{
            },br[9]{
            };
            memcpy(ar,q,8);
            memcpy(br,q+9,8);
            uint32_t av=0,bv=0;
            if(!StudioRC3::parseHex(ar,8,av)||!StudioRC3::parseHex(br,8,bv)||av!=asm32.revision||bv!=basicDraft.revision){
                webReply(409,"Draft changed; reopen file and confirm again");
                return;
            }
            ref=q+18;
        }
        unsigned i;
        if(webFileIndex(ref,i)&&!entries[i].directory){
            const auto kind=FileBrowser7::kind(entries[i].name);
            if(!revisionBound&&(kind==FileBrowser7::Asm||kind==FileBrowser7::Basic)){
                webReply(409,"Source replacement requires revision-bound files-open56");
                return;
            }
            selected=i;
            ok=openSelected(true);
            if(ok&&transitionPending50){
                webReply(202,"Confirmation pending");
                return;
            }
        }
    }
    else if(!strcmp(c,"academy-check")&&view==DEBUG){
        academyCheck136();
        webReply(200,academyResult136);
        return;
    }
    else if(!strncmp(c,"example-open:",13)&&StudioRC3::parseHex(c+13,2,v)&&v<studioExampleCount){
        if(freeEditor&&freeEditor->length()&&asm32.modified()){
            webReply(409,"Unsaved ASM draft: use asm-replace56");
            return;
        }
        ok=studioOpenExample(v);
    }
    else if(!strncmp(c,"mem:",4)&&StudioRC3::parseHex(c+4,6,v)){
        if(view==DEBUG)debugMemoryJump20(v);
        else memoryJump(v);
        ok=true;
    }
    else if(view==DEBUG&&!strncmp(c,"debug-page20:",13)&&StudioRC3::parseHex(c+13,1,v)&&v<4){
        debugPage9=v;
        doubleRow=-1;
        ok=true;
    }
    else if(view==DEBUG&&ready&&!strcmp(c,"dis-follow20")){
        disFollow=true;
        doubleRow=-1;
        ok=true;
    }
    else if(view==DEBUG&&ready&&mex_is_stopped()&&!strncmp(c,"dis-address20:",14)&&StudioRC3::parseHex(c+14,6,v)&&!(v&1)){
        disHistory24.clear();
        disApproximate24=false;
        disAddress=v;
        disFollow=false;
        doubleRow=-1;
        ok=true;
    }
    else if(view==DEBUG&&ready&&mex_is_stopped()&&(!strcmp(c,"dis-prev20")||!strcmp(c,"dis-next20"))){
        scrollDis(!strcmp(c,"dis-prev20")?-1:1);
        ok=true;
    }
    else if(view==DEBUG&&ready&&mex_is_stopped()&&!strcmp(c,"step-out23")&&!strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
        ok=debugStepOut23();
    }
    else if(view==DEBUG&&ready&&mex_is_stopped()&&!strncmp(c,"step-out26:",11)&&strlen(c)==12&&c[11]>='0'&&c[11]<='2'&&!strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
        ok=debugStepOut23(unsigned(c[11]-'0'));
    }
    else if(view==DEBUG&&ready&&mex_is_stopped()&&!strcmp(c,"bp-clear23")&&!strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
        mex_breakpoint_clear();
        mex_conditional_clear();
        ok=true;
    }
    else if(view==DEBUG&&ready&&mex_is_stopped()&&!strcmp(c,"cond-clear23")){
        mex_conditional_clear();
        ok=true;
    }
    else if(view==DEBUG&&ready&&mex_is_stopped()&&!strncmp(c,"cond-set23:",11)){
        const char* q=c+11;
        if(strlen(q)==19&&q[6]==':'&&q[8]==':'&&q[10]==':'){
            char addr[7]={
            };
            memcpy(addr,q,6);
            char reg[2]={
                q[7],0
            },cmp[2]={
                q[9],0
            };
            uint32_t a=0,r=0,m=0,value=0;
            if(StudioRC3::parseHex(addr,6,a)&&StudioRC3::parseHex(reg,1,r)&&StudioRC3::parseHex(cmp,1,m)&&StudioRC3::parseHex(q+11,8,value))ok=mex_conditional_set_ex(a,r,m,value)!=0;
        }
    }
    else if(view==DEBUG&&ready&&mex_is_stopped()&&!strncmp(c,"run-to20:",9)&&StudioRC3::parseHex(c+9,6,v)){
        ok=debugRunTo20(v);
    }
    else if(!strcmp(c,"abort-board63")){
        if(!ready||!powerOn||basicSending||strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
            webReply(409,"ABORT requires explicit confirmation and idle transfer");
            return;
        }
        ok=abortBoard43();
    }
    else if(ready){
        if(!strcmp(c,"run")){
            if(mex_is_stopped()){
                captureDebugBefore();
                debugCompare=mex_resume();
                ok=debugCompare;
            }
            else ok=true;
        }
        else if(!strcmp(c,"stop")){
            doubleRow=-1;
            disFollow=true;
            mex_pause();
            ok=true;
        }
        else if(!strcmp(c,"reset")&&!basicSending){
            requestReset49();
            if(transitionPending50){
                webReply(202,"Confirmation pending");
                return;
            }
            ok=true;
        }
        else if(!strcmp(c,"basic")){
            startBasic();
            ok=view==TERM&&!strcmp(programName,"Tiny BASIC 1.2");
        }
        else if(!strcmp(c,"replay-confirmed")&&view==DEBUG){
            if((basicActive()||protectedObject52())&&entryKnown&&mex_entry_available()){
                requestTransition50(Transition50::Replay);
                ok=transitionPending50;
                if(ok){
                    webReply(202,"Confirmation pending");
                    return;
                }
            }
            else ok=replayEntry15();
        }
        else if(mex_is_stopped()){
            if(!strcmp(c,"step")||!strcmp(c,"over")){
                doubleRow=-1;
                captureDebugBefore();
                debugCompare=mex_step(!strcmp(c,"over"));
                ok=debugCompare;
            }
            else if(!strcmp(c,"entry")&&entryKnown){
                ok=mex_set_debug_register(MEX_PC,entryPC);
                if(ok){
                    debugCompare=false;
                    disFollow=true;
                }
            }
            else if(!strncmp(c,"entry-set:",10)&&StudioRC3::parseHex(c+10,6,v)&&mex_capture_entry_at(v)){
                entryKnown=true;
                entryAsmMap41=loadedMapValid;
                entryPC=v;
                disFollow=true;
                debugCompare=false;
                ok=true;
            }
            else if(!strcmp(c,"trace-toggle")){
                mex_trace_enable(!mex_trace_enabled());
                ok=true;
            }
            else if(!strcmp(c,"trace-clear")){
                ok=mex_trace_clear();
                tracePage=0;
            }
            else if(!strcmp(c,"trace-next")){
                if(tracePage+8<mex_trace_count())tracePage+=8;
                ok=true;
            }
            else if(!strcmp(c,"trace-prev")){
                tracePage=tracePage>=8?tracePage-8:0;
                ok=true;
            }
            else if(!strcmp(c,"bp-pc")){
                ok=mex_breakpoint(mex_reg(MEX_PC))>=0;
            }
            else if(!strncmp(c,"irq:",4)&&StudioRC3::parseHex(c+4,1,v)&&v>=1&&v<=7){
                ok=mex_irq(v,1);
                if(ok){
                    debugCompare=false;
                    disFollow=true;
                }
            }
            else if(!strncmp(c,"watch-range27:",14)){
                const char* q=c+14;
                uint32_t addr;
                if(strlen(q)>=7&&q[0]>='0'&&q[0]<='3'&&q[1]==':'&&q[2]>='0'&&q[2]<='3'&&q[3]==':'&&
                (q[4]=='1'||q[4]=='2'||q[4]=='4')&&q[5]==':'&&StudioRC3::parseHex(q+6,6,addr))
                ok=mex_watchpoint_set_range27(q[0]-'0',addr,q[2]-'0',q[4]-'0');
            }
            else if(!strncmp(c,"watch:",6)){
                const char* q=c+6;
                unsigned slot,mode;
                uint32_t addr;
                if(strlen(q)>=5&&q[0]>='0'&&q[0]<='3'&&q[1]==':'&&q[2]>='0'&&q[2]<='3'&&q[3]==':'&&StudioRC3::parseHex(q+4,6,addr)){
                    slot=q[0]-'0';
                    mode=q[2]-'0';
                    ok=mex_watchpoint_set_slot(slot,addr,mode);
                }
            }
            else if(!strcmp(c,"pc-source")){
                debugSource();
                ok=true;
            }
            else if(!strncmp(c,"bp:",3)&&StudioRC3::parseHex(c+3,6,v)){
                ok=mex_breakpoint(v)>=0;
            }
            else if(!strncmp(c,"flag:",5)&&StudioRC3::parseHex(c+5,1,v)&&v<5){
                ok=mex_set_debug_register(MEX_SR,mex_reg(MEX_SR)^(16u>>v));
                debugCompare=false;
            }
            else if(!strncmp(c,"reg:",4)||!strncmp(c,"poke:",5)){
                bool reg=c[0]=='r';
                const char* begin=c+(reg?4:5);
                const char* equal=strchr(begin,':');
                if(equal&&equal-begin<=6&&equal>begin){
                    char id[7]{
                    };
                    memcpy(id,begin,equal-begin);
                    uint32_t idx,val;
                    if(StudioRC3::parseHex(id,6,idx)&&StudioRC3::parseHex(equal+1,reg?8:2,val)){
                        if(reg&&idx<20){
                            ok=mex_set_debug_register(MexRegister(idx),val);
                            debugCompare=false;
                        }
                        else if(!reg&&idx<=0xffffffu){
                            ok=view==MEM?(memExplorer.width==1&&memoryWrite(idx,1,val)):mex_poke(idx,uint8_t(val));
                            if(ok){
                                forgetRam32();
                                debugCompare=false;
                            }
                        }
                    }
                }
            }
        }
    }
    dirty=true;
    webReply(ok?200:409,ok?"OK":"Action refused: STOP / ROM / address / command");
}

#include "CaptureWeb59_impl.h"
void beginWeb(){
    captureWebRoutes59();
    const char* fileHeaders[]={
        "X-MEX-File-Action"
    };
    web.collectHeaders(fileHeaders,1);
    web.on("/",HTTP_GET,[]{web.send_P(200,"text/html; charset=utf-8",WEB_STUDIO_RC3);});
    web.on("/studio/state",HTTP_GET,webState);
    web.on("/studio/action",HTTP_POST,webStudioAction);
    web.on("/studio/native33",HTTP_POST,webNative33);
    web.on("/studio/loaded33",HTTP_GET,webLoadedSource33);
    web.on("/studio/source",HTTP_GET,webSourceGet);
    web.on("/studio/source",HTTP_POST,webSourcePut);
    web.on("/studio/load",HTTP_POST,[]{webLoadS19(true);});
    web.on("/studio/load-ram23",HTTP_POST,[]{webLoadS19(false);});
    web.on("/studio/file",HTTP_GET,webFile);
    web.on("/basic/source",HTTP_POST,[]{String body=web.arg("plain");if(!allowedWeb()||transitionPending50||captureReady47||view!=BASIC||basicSending||body.length()>=Basic8::Capacity+20u||strlen(body.c_str())!=body.length()){webReply(409,"BASIC draft unavailable");return;}
        const char* src=body.c_str();
        char expected[32];snprintf(expected,sizeof expected,"REV %u\n",basicDraft.revision);
        if(strncmp(src,"REV ",4)){webReply(400,"BASIC revision required");return;}
        if(strncmp(src,expected,strlen(expected))){webReply(409,"BASIC revision changed; reload or confirm again");return;}
        src+=strlen(expected);Basic8::Check check{};
        if(basicDirty55()&&strcmp(src,basicDraft.text)&&strcmp(web.header("X-MEX-File-Action").c_str(),"confirmed")){
            webReply(409,"Unsaved BASIC draft: explicit confirmation required");return;
        }
        if(!basicDraft.assign(src,&check)){char err[120];snprintf(err,sizeof err,"BASIC line %u: %s",check.row,check.error);webReply(400,err);return;}dirty=true;webReply(200,"OK");});
    web.on("/terminal",HTTP_GET,[]{String out;out.reserve(5200);for(uint32_t i=terminal.first();i<=terminal.last();i++){out+=terminal.line(i);out+='\n';}web.send(200,"text/plain",out);});
    web.on("/term/enter",HTTP_POST,[]{webReply(allowedWeb()&&view==TERM&&!basicActive()&&!userTerminalBusy54()&&sendText("\r")?200:409,"ENTER");});
    web.on("/command",HTTP_POST,[]{String cmd=web.arg("plain");if(!allowedWeb()||view!=TERM||userTerminalBusy54()||!ready||mex_is_stopped()||cmd.length()>119||cmd.indexOf('\r')>=0||cmd.indexOf('\n')>=0||strlen(cmd.c_str())!=cmd.length()||mex_pending_input()+cmd.length()+1>4096){webReply(409,"CPU / command unavailable");return;}for(unsigned i=0;i<cmd.length();i++)if((unsigned char)cmd[i]<32||(unsigned char)cmd[i]>126){webReply(400,"Printable ASCII required");return;}if(basicActive()&&(inputLen||serialLen54||serialInvalid54)){webReply(409,"BASIC: another input line is pending");return;}if(basicActive()&&isNewCommand51(cmd.c_str())){
            requestTransition50(Transition50::BasicNew);webReply(transitionPending50?202:409,transitionPending50?"Confirmation pending":message);return;
        }
        if(basicActive()&&(termAscii||newPrefix54(cmd.c_str()))){webReply(409,"BASIC: protected line input; enter NEW alone");return;}
        char wire[121];snprintf(wire,sizeof wire,"%s%s",cmd.c_str(),termAscii?"":"\r");if(!sendText(wire)){webReply(409,"RX unavailable");return;}if(!termAscii)history8(cmd.c_str());termOffset=0;webReply(200,"OK");});
    web.begin();
    webUp=true;
}
