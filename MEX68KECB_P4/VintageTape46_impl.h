// UI-owned virtual transport. No writes in draw(), no automatic Flash
// saves, no raw PORT 4 claims. Machine changes happen only at verified PLAY end.
#include "Grundig461.h"
namespace K46 = Cassette46;
struct VintageTape46 {
    unsigned cassette=1, face=1, filter=0, recType=0;// 0 legacy; filter 0 all / 1 BAS / 2 ASM / 3 machine
    unsigned page=0, total=0, selected=0, rows=0, high=0, labelRevision=0;
    uint32_t end=0, generation=0, lastPaint=0, playSerial=0;
    bool catalogOK=false, fast=false, refresh=true, audioUnavailable=false, wavMode=false;
    unsigned dialog=0;// 1 collection, 2 label, 3 range, 4 help, 5 preview, 6 S19 name
    bool manualRange=false;
    unsigned rangeField=0;
    uint32_t rangeStart=0x1400,rangeEnd=0x14FF,rangeEntry=0x1400;
    char rangeInput[3][5]={
        {
            '1','4','0','0',0
        },{
            '1','4','F','F',0
        },{
            '1','4','0','0',0
        }
    };
    char labels[K46::Count][33]{
    };
    char labelInput[33]{
    };
    K46::Record record[K46::Rows]{
    };
    K46::Transport transport{
    };
    char* buffer=nullptr;
    size_t length=0;
    K46::Payload payload{
    };
    char target[FileBrowser7::PathSize]{
    };
    uint32_t revision=0, confirmGeneration=0, confirmAt=0, confirmRevision=0;
    unsigned confirmOp=0;
    int touchKey=-1;
    uint32_t touchAt=0;
    bool returnAfter=false, tutorOrigin=false;
    bool capturedBasic47=false;
    unsigned bankCounts[K46::Count][2]{
    };
    bool bankKnown=false;
    bool bankProtected[K46::Count]{
    }, bankProtectionUnknown[K46::Count]{
    };
    unsigned protectRevision[K46::Count]{
    };
    char recordName[33]{
    };
    unsigned helpPrevious=0, helpKey=0, previewFilter=0;
    uint32_t helpAt462=0;
};
static VintageTape46* k46=nullptr;
static View machineTapeOrigin52=TERM;
static bool tape46Ensure(){
    if(k46)return true;
    void* p=heap_caps_malloc(sizeof(VintageTape46),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(!p){
        notice(tr("Memoire cassette insuffisante","Not enough tape memory"));
        return false;
    }
    k46=new(p) VintageTape46{
    };
    return true;
}
static unsigned tape46Percent();
static bool tape46Busy(){
    return k46&&k46->transport.active();
}
static bool tape46Ready(){
    if(!powerOn||!SafeSD::mounted||basicSending||basicWaitTutor38){
        notice(tr("Carte SD requise / transfert actif","SD required / transfer active"));
        return false;
    }
    if(ready&&!mex_is_stopped())mex_pause();
    return true;
}
static void tape46Free(){
    if(!k46)return;
    if(TapeAudio9::dataMode46)TapeAudio9::stop();
    if(k46->buffer){
        heap_caps_free(k46->buffer);
        k46->buffer=nullptr;
    }
    k46->length=0;
    k46->payload={
    };
}
static void tape46Stop(bool report=true){
    if(k46){
        k46->transport.stop();
        k46->confirmOp=0;
        k46->touchKey=-1;
        tape46Free();
    }
    if(TapeAudio9::playing)TapeAudio9::stop();
    if(report)notice(tr("Arret","Stopped"));
    dirty=true;
}
static void tape46Leave(){
    if(!k46)return;
    const bool captured=k46->capturedBasic47&&captureReady47;
    const bool cancelMachine=machineSaving52;
    const bool resumeMachine=cancelMachine&&machineWasRunning52&&transitionContext52();
    tape46Stop(false);
    if(cancelMachine){
        transitionPending50=transitionMachine52=machineSaving52=machineWasRunning52=false;
        releaseS1951();
        if(resumeMachine&&mex_is_stopped())mex_resume();
    }
    k46->dialog=0;
    k46->returnAfter=false;
    k46->tutorOrigin=false;
    k46->capturedBasic47=false;
    captureReady47=false;
    if(captured){
        captureTransition47=false;
        transitionPending50=false;
        releaseS1951();
    }
    if(captured&&basicActive()&&mex_is_stopped())mex_resume();
}
static void tape46Enter(){
    if(tape46Ensure()){
        k46->refresh=true;
        k46->dialog=0;
        k46->confirmOp=0;
    }
}
static bool tape46TypeVisible(K46::Type t,unsigned filter){
    return !filter||(filter==1&&t==K46::Type::Basic)||(filter==2&&(t==K46::Type::Asm||t==K46::Type::Machine))||(filter==3&&t==K46::Type::Machine);
}
static const char* tape46TypeLabel(K46::Type t){
    return t==K46::Type::Basic?"BAS":t==K46::Type::Asm?"ASM":"S19";
}
static K46::Type tape46RecordType(){
    return k46->recType==0?K46::Type::Basic:k46->recType==1?K46::Type::Asm:K46::Type::Machine;
}
static const char* tape46TypeName(K46::Type t){
    return t==K46::Type::Basic?tr("Source BASIC","BASIC source"):t==K46::Type::Asm?tr("Source ASM","ASM source"):tr("Code machine RAM","RAM machine code");
}
static const char* tape46SourceName(K46::Type t){
    return t==K46::Type::Basic?(k46&&k46->capturedBasic47?captureName47:basicName32):t==K46::Type::Asm?(freeEditor?freeEditor->draft.name:"PROGRAM.ASM"):programName;
}
static uint32_t tape46Revision(K46::Type t){
    if(t==K46::Type::Basic)return basicDraft.revision;
    if(t==K46::Type::Asm)return asm32.revision;
    return ready?uint32_t(mex_cycles()):0;
}
static void tape46Time(char* dst,size_t cap,uint32_t ms){
    snprintf(dst,cap,"%02lu:%02lu",(unsigned long)(ms/60000u),(unsigned long)((ms/1000u)%60u));
}
static void tape46DefaultLabels(){
    for(unsigned i=0;i<K46::Count;++i)if(!k46->labels[i][0])snprintf(k46->labels[i],33,"%s %02u",tr("Cassette","Tape"),i+1);
}
struct Tape46Index {
    SafeSD::Entry sd[K46::Limit+1]{
    };
    K46::Record rec[K46::Limit]{
    };
    unsigned labelRevision[K46::Count]{
    };
    unsigned labelNext[K46::Count]{
    };
    bool labelInvalid[K46::Count]{
    };
    unsigned protectRevision[K46::Count]{
    };
    bool protectInvalid[K46::Count]{
    };
};
struct Tape46Lease {
    Tape46Index* p=nullptr;
    Tape46Lease(){
        void* mem=heap_caps_malloc(sizeof(Tape46Index),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        if(mem)p=new(mem) Tape46Index{
        };
    }
    ~Tape46Lease(){
        if(p)heap_caps_free(p);
    }
    Tape46Lease(const Tape46Lease&)=delete;
};
static bool tape46Refresh(bool selectLast=false){
    if(!tape46Ensure()||tape46Busy()||view!=TAPE)return false;
    auto& t=*k46;
    t.bankKnown=false;
    t.refresh=false;
    t.wavMode=false;
    t.confirmOp=0;
    tapePath9[0]=0;
    t.catalogOK=false;
    t.rows=t.total=t.high=0;
    t.end=0;
    t.selected=0;
    ++t.generation;
    for(auto& row:t.record)row={
    };
    if(TapeAudio9::playing)TapeAudio9::stop();
    tape46DefaultLabels();
    if(!tape46Ready())return false;
    Tape46Lease lease;
    if(!lease.p){
        notice(tr("Catalogue : PSRAM insuffisante","Catalog: insufficient PSRAM"));
        return false;
    }
    auto& ix=*lease.p;
    t.bankKnown=false;
    memset(t.bankCounts,0,sizeof t.bankCounts);
    const char* root=t.cassette?K46::Root:"/MEX68K/tapes/basic";
    bool complete=false;
    unsigned n=SafeSD::list(root,ix.sd,K46::Limit+1,0,true,&complete);
    if(!complete||n>K46::Limit){
        notice(tr("Catalogue incomplet (limite 512)","Incomplete catalog (512 limit)"));
        return false;
    }
    unsigned count=0;
    bool clean=true;
    for(unsigned i=0;i<n;++i){
        const auto& e=ix.sd[i];
        if(t.cassette){
            // Pending records reserve their positions and prevent append until reviewed.
            K46::Record r;
            if(K46::parseLeaf(e.name,r,true)){
                if(!r.pending&&!e.directory&&r.cassette>=1&&r.cassette<=K46::Count&&r.face>=1&&r.face<=2)++t.bankCounts[r.cassette-1][r.face-1];
                if(r.cassette==t.cassette&&r.face==t.face){
                    if(e.directory)clean=false;
                    r.bytes=e.bytes;
                    ix.rec[count++]=r;
                }
                continue;
            }
            unsigned c=0,rev=0;
            if(K46::parseProtection(e.name,c,rev)){
                if(e.directory||rev==ix.protectRevision[c-1])ix.protectInvalid[c-1]=true;
                ix.protectRevision[c-1]=max(ix.protectRevision[c-1],rev);
                continue;
            }
            if(!strncasecmp(e.name,"K46P",4)){
                uint32_t bank=0;
                if(strlen(e.name)>=6&&K46::number(e.name+4,2,10,bank)&&bank>=1&&bank<=K46::Count)ix.protectInvalid[bank-1]=true;
                continue;
            }
            if(K46::parseLabel(e.name,c,rev)){
                if(e.directory||rev==ix.labelRevision[c-1])ix.labelInvalid[c-1]=true;
                ix.labelNext[c-1]=max(ix.labelNext[c-1],rev);
                ix.labelRevision[c-1]=max(ix.labelRevision[c-1],rev);
            }
            else{
                // Any malformed record using the active cassette/face prefix is ambiguous.
                char prefix[9];
                snprintf(prefix,sizeof prefix,"K46C%02u%c",t.cassette,t.face==1?'A':'B');
                if(!strncasecmp(e.name,prefix,7))clean=false;
                char label[8];
                snprintf(label,sizeof label,"K46L%02u_",t.cassette);
                if(!strncasecmp(e.name,label,7))ix.labelInvalid[t.cassette-1]=true;
            }
        }
        else{
            if(e.directory||FileBrowser7::kind(e.name)!=FileBrowser7::Basic||!FileBrowser7::component(e.name))continue;
            unsigned a=tapeOrdinal45(e.name,1),b=tapeOrdinal45(e.name,2);
            if((t.face==1&&!a)||(t.face==2&&!b)||(t.face==0&&(a||b)))continue;
            if(!e.bytes||e.bytes>=Basic8::Capacity||strlen(e.name)>=sizeof(K46::Record{}.leaf))continue;
            K46::Record r;
            r.legacy=true;
            r.type=K46::Type::Basic;
            r.face=t.face;
            r.ordinal=a?a:b;
            r.bytes=e.bytes;
            r.length=K46::duration(size_t(e.bytes));
            snprintf(r.leaf,sizeof r.leaf,"%s",e.name);
            snprintf(r.title,sizeof r.title,"%.80s",(a||b)?e.name+9:e.name);
            ix.rec[count++]=r;
        }
    }
    if(t.cassette){
        // Fail closed if protection metadata is malformed, pending or unreadable.
        for(unsigned i=0;i<K46::Count;++i){
            t.bankProtected[i]=false;
            t.bankProtectionUnknown[i]=ix.protectInvalid[i];
            t.protectRevision[i]=ix.protectRevision[i];
            if(t.protectRevision[i]&&!t.bankProtectionUnknown[i]){
                char path[80],value[8]{
                };
                size_t bytes=0;
                snprintf(path,sizeof path,"%s/K46P%02u_%04u.TXT",K46::Root,i+1,t.protectRevision[i]);
                if(!SafeSD::readText(path,value,sizeof value,bytes)||!K46::validProtection(value,bytes))t.bankProtectionUnknown[i]=true;
                else t.bankProtected[i]=bytes==4;
            }
        }
        // Latest immutable label record per collection, read only when valid.
        for(unsigned i=0;i<K46::Count;++i){
            snprintf(t.labels[i],33,"%s %02u",tr("Cassette","Tape"),i+1);
            if(!ix.labelRevision[i]||ix.labelInvalid[i])continue;
            char path[80],name[34];
            size_t bytes=0;
            snprintf(path,sizeof path,"%s/K46L%02u_%04u.TXT",K46::Root,i+1,ix.labelRevision[i]);
            if(SafeSD::readText(path,name,sizeof name,bytes)&&K46::validLabel(name,bytes))snprintf(t.labels[i],33,"%s",name);
            else ix.labelInvalid[i]=true;
        }
        t.labelRevision=ix.labelInvalid[t.cassette-1]?10000:ix.labelNext[t.cassette-1];
    }
    std::sort(ix.rec,ix.rec+count,[](const K46::Record& a,const K46::Record& b){
        if(a.ordinal!=b.ordinal)return a.ordinal<b.ordinal;
        return strcasecmp(a.leaf,b.leaf)<0;
    });
    unsigned visible=0;
    uint32_t end=0;
    unsigned prev=0;
    for(unsigned i=0;i<count;++i){
        auto& r=ix.rec[i];
        if(!t.cassette){
            if(!r.ordinal)r.ordinal=i+1;
            r.start=end;
        }
        else if(r.ordinal<=prev||r.start<end||r.pending||r.bytes>K46::MaxRecord||!r.bytes)clean=false;
        prev=r.ordinal;
        t.high=max(t.high,r.ordinal);
        end=max(end,r.start+r.length+K46::GapMs);
        if(!r.pending&&tape46TypeVisible(r.type,t.filter))++visible;
    }
    t.end=min(end,K46::FaceMs);
    t.total=visible;
    if(selectLast&&visible)t.page=(visible-1)/K46::Rows*K46::Rows;
    if(t.page>=visible)t.page=visible?(visible-1)/K46::Rows*K46::Rows:0;
    unsigned item=0;
    for(unsigned i=0;i<count;++i){
        const auto& r=ix.rec[i];
        if(r.pending||!tape46TypeVisible(r.type,t.filter))continue;
        if(item>=t.page&&t.rows<K46::Rows)t.record[t.rows++]=r;
        ++item;
    }
    if(selectLast&&t.rows)t.selected=t.rows-1;
    t.transport.pos=t.rows?t.record[t.selected].start:0;
    t.catalogOK=clean;
    t.bankKnown=t.cassette!=0;
    if(!clean)notice(tr("Catalogue ambigu : lecture seule / verifier SD","Ambiguous catalog: read only / inspect SD"));
    else if(!t.cassette)notice(tr("Anciennes archives : temps simule non historique","Legacy archives: simulated, not historical time"));
    else notice(tr("Cassette prete - simulation de stockage","Tape ready - storage simulation"));
    dirty=true;
    return true;
}
static bool tape46SelectCassette(unsigned c){
    if(!tape46Ensure()||c>K46::Count||tape46Busy())return false;
    k46->cassette=c;
    k46->face=c?1:0;
    k46->page=0;
    k46->dialog=0;
    return tape46Refresh();
}
static bool tape46ChangeFace(unsigned face){
    if(!k46||tape46Busy()||face>2||(!face&&k46->cassette))return false;
    k46->face=face;
    k46->page=0;
    return tape46Refresh();
}
static bool tape46SelectRow(unsigned row){
    if(!k46||row>=k46->rows||tape46Busy())return false;
    auto& t=*k46;
    t.selected=row;
    t.confirmOp=0;
    ++t.generation;
    const uint32_t pos=t.record[row].start;
    if(t.transport.pos!=pos){
        const uint32_t distance=t.transport.pos>pos?t.transport.pos-pos:pos-t.transport.pos;
        t.transport.begin(t.transport.pos>pos?K46::Motion::Rew:K46::Motion::Forward,t.transport.pos,pos,millis(),max(12u,unsigned(distance/1800u+1u)));
    }
    dirty=true;
    return true;
}
static bool tape46Page(int direction){
    if(!k46||tape46Busy())return false;
    auto& t=*k46;
    if(direction==0&&t.page==0)return t.rows?tape46SelectRow(0):true;
    if(direction<0&&t.selected>0)return tape46SelectRow(t.selected-1);
    if(direction>0&&t.selected+1<t.rows)return tape46SelectRow(t.selected+1);
    const uint32_t previous=t.transport.pos;
    if(direction==0)t.page=0;
    else if(direction<0&&t.page)t.page=t.page>=K46::Rows?t.page-K46::Rows:0;
    else if(direction>0&&t.page+K46::Rows<t.total)t.page+=K46::Rows;
    else return false;
    if(!tape46Refresh())return false;
    t.transport.pos=previous;
    return !t.rows||tape46SelectRow(direction<0?t.rows-1:0);
}
static bool tape46NewBuffer(){
    tape46Free();
    k46->buffer=(char*)heap_caps_malloc(K46::MaxRecord+1,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(!k46->buffer){
        notice(tr("Tampon cassette PSRAM indisponible","Tape PSRAM buffer unavailable"));
        return false;
    }
    return true;
}
static bool tape46Range(uint32_t first,uint32_t last,uint32_t entry){
    if(first<MEX_ASM_BASE||last>=0x8000u||last<=first||entry<first||entry>=last||(entry&1u))return false;
    // Validate the real encoded size against a complete C60 side (S1 with 32-byte blocks + S9).
    const uint32_t count=last-first+1u;
    const uint32_t bytes=count*2u+((count+31u)/32u)*11u+11u;
    const uint32_t dur=K46::duration(bytes);
    if(!dur||dur>K46::FaceMs)return false;
    return true;
}
static bool tape46SetRange(uint32_t first,uint32_t last,uint32_t entry){
    if(machineSaving52)return false;
    if(!k46||tape46Busy()||!tape46Range(first,last,entry)){
        notice(tr("Plage RAM invalide : 0900-7FFF, entree paire incluse","Invalid RAM range: 0900-7FFF, even entry inside"));
        return false;
    }
    auto& t=*k46;
    t.manualRange=true;
    t.recordName[0]=0;
    t.rangeStart=first;
    t.rangeEnd=last;
    t.rangeEntry=entry;
    t.confirmOp=0;
    t.dialog=0;
    t.recType=2;
    notice(tr("Plage RAM choisie. REC pour enregistrer","RAM range selected. REC to record"));
    dirty=true;
    return true;
}
static void tape46OpenRange(){
    if(machineSaving52)return;
    if(!k46||tape46Busy())return;
    auto& t=*k46;
    t.recType=2;
    t.confirmOp=0;
    t.dialog=3;
    t.rangeField=0;
    snprintf(t.rangeInput[0],5,"%04lX",(unsigned long)t.rangeStart);
    snprintf(t.rangeInput[1],5,"%04lX",(unsigned long)t.rangeEnd);
    snprintf(t.rangeInput[2],5,"%04lX",(unsigned long)t.rangeEntry);
    dirty=true;
}
static bool tape46KnownObject52(){
    return ready&&!basicActive()&&entryKnown&&objectKnown52()&&entryPC==objectEntry52&&
    entryPC>=MEX_ASM_BASE&&objectContains52(entryPC-MEX_ASM_BASE)&&
    objectContains52(entryPC-MEX_ASM_BASE+1);
}
static bool tape46Machine(char* out,size_t cap,size_t& n){
    n=0;
    if(k46&&k46->manualRange){
        const auto& t=*k46;
        if(!ready||!mex_is_stopped()||!tape46Range(t.rangeStart,t.rangeEnd,t.rangeEntry))return false;
        for(uint32_t address=t.rangeStart;address<=t.rangeEnd;){
            uint16_t start=uint16_t(address);
            uint8_t data[32];
            unsigned count=0;
            while(address<=t.rangeEnd&&count<sizeof data){
                const int v=mex_peek(address++);
                if(v<0||v>255)return false;
                data[count++]=uint8_t(v);
            }
            if(!K46::srec(out,cap,n,'1',start,data,count))return false;
        }
        return K46::srec(out,cap,n,'9',uint16_t(t.rangeEntry),nullptr,0);
    }
    if(tape46KnownObject52()&&mex_is_stopped()){
        for(unsigned off=0;off<objectSpan52;){
            if(!objectContains52(off)){
                ++off;
                continue;
            }
            const unsigned first=off;
            uint8_t data[32];
            unsigned count=0;
            while(count<sizeof data&&objectContains52(off)){
                const int v=mex_peek(MEX_ASM_BASE+off++);
                if(v<0||v>255)return false;
                data[count++]=uint8_t(v);
            }
            if(!K46::srec(out,cap,n,'1',uint16_t(MEX_ASM_BASE+first),data,count))return false;
        }
        return K46::srec(out,cap,n,'9',uint16_t(entryPC),nullptr,0);
    }
    // Legacy mapped ASM fallback. Export its actual RAM bytes,
    // never the stale source or a synthetic re-assembly. No I/O bus reads.
    if(!ready||!mex_is_stopped()||!entryKnown||!entryAsmMap41||!loadedMapValid||ramUncertain32||!loadedSource33||!loadedSource33->span||loadedSource33->span>MEX_ASM_RAM||
    entryPC<MEX_ASM_BASE||entryPC>=0x8000u||!loadedSource33->contains(entryPC-MEX_ASM_BASE))return false;
    auto& snap=*loadedSource33;
    for(unsigned off=0;off<snap.span;){
        if(!snap.contains(off)){
            ++off;
            continue;
        }
        const unsigned first=off;
        uint8_t data[32];
        unsigned bytes=0;
        while(off<snap.span&&bytes<sizeof data&&snap.contains(off)){
            int v=mex_peek(MEX_ASM_BASE+off);
            if(v<0||v>255)return false;
            data[bytes++]=uint8_t(v);
            ++off;
        }
        if(!K46::srec(out,cap,n,'1',uint16_t(MEX_ASM_BASE+first),data,bytes))return false;
    }
    return K46::srec(out,cap,n,'9',uint16_t(entryPC),nullptr,0);
}
static void tape46StartAudio(uint32_t offset=0){
    auto& t=*k46;
    t.audioUnavailable=false;
    if(!t.fast&&t.payload.text){
        t.audioUnavailable=!TapeAudio9::playData46(t.payload.text,t.payload.size,offset);
    }
}
static bool tape46Record(){
    if(k46&&k46->capturedBasic47&&k46->recType!=0)return false;
    if(!k46||tape46Busy()||!tape46Ready())return false;
    auto& t=*k46;
    if(!t.cassette){
        t.dialog=1;
        notice(tr("Choisir une cassette pour REC","Select a tape for REC"));
        return true;
    }
    if(!t.bankKnown||t.bankProtected[t.cassette-1]||t.bankProtectionUnknown[t.cassette-1]){
        notice(tr("Cassette protegee / statut incertain - REC refuse","Tape protected / unknown status - REC refused"));
        return false;
    }
    if(!t.catalogOK){
        notice(tr("Catalogue non qualifie - REC refuse","Catalog not qualified - REC refused"));
        return false;
    }
    const K46::Type type=tape46RecordType();
    if(machineSaving52&&(type!=K46::Type::Machine||t.manualRange||!transitionContext52())){
        notice(tr("REC : code machine charge uniquement","REC: loaded machine code only"));
        return false;
    }
    if(type==K46::Type::Machine&&basicActive()&&!t.manualRange){
        notice(tr("Sauvegarder le BASIC via LIST","Save BASIC through LIST"));
        return false;
    }
    if(type==K46::Type::Machine&&!t.manualRange&&!tape46KnownObject52()&&(!entryKnown||!entryAsmMap41||!loadedMapValid||ramUncertain32)){
        tape46OpenRange();
        return true;
    }
    const uint32_t revision=tape46Revision(type);
    if(t.confirmOp!=1||t.confirmGeneration!=t.generation||t.confirmRevision!=revision||millis()-t.confirmAt>8000){
        t.confirmOp=1;
        t.confirmGeneration=t.generation;
        t.confirmRevision=revision;
        t.confirmAt=millis();
        notice(tr("REC : retoucher la touche rouge pour confirmer","REC: tap the red key again to confirm"));
        dirty=true;
        return true;
    }
    t.confirmOp=0;
    // Re-read directory immediately before reserving a position. No append on ambiguous catalogue.
    if(!tape46Refresh()||!t.catalogOK||!t.bankKnown||t.bankProtected[t.cassette-1]||t.bankProtectionUnknown[t.cassette-1]||t.high>=9999||!tape46NewBuffer())return false;
    const char* source=nullptr;
    size_t bytes=0;
    char name[80];
    unsigned profile=0;
    snprintf(name,sizeof name,"%.79s",tape46SourceName(type));
    if(type==K46::Type::Basic){
        source=t.capturedBasic47?(captureReady47?basicWire:nullptr):basicCanonical34(true);
        if(source)bytes=strlen(source);
    }
    else if(type==K46::Type::Asm){
        if(freeEditor&&FreeTextEditor::valid(freeEditor->draft.text)){
            source=freeEditor->draft.text;
            bytes=freeEditor->length();
            profile=asmProfile42;
        }
    }
    else {
        if(textBuffer&&tape46Machine(textBuffer,128*1024,bytes)){
            source=textBuffer;
            if(t.manualRange){
                if(t.recordName[0])snprintf(name,sizeof name,"%s",t.recordName);
                else snprintf(name,sizeof name,"RAM_%04lX",(unsigned long)t.rangeStart);
            }
            char* ext=strrchr(name,'.');
            if(ext)*ext=0;
            if(strlen(name)>75)name[75]=0;
            strcat(name,".S19");
        }
    }
    if(type==K46::Type::Machine&&!K46::validName(name))snprintf(name,sizeof name,"RAM_%04X.S19",entryPC);
    if(!source||!bytes){
        tape46Free();
        notice(tr("Aucune source valide / assembler puis charger pour S19","No valid source / assemble and load for S19"));
        return false;
    }
    const uint32_t dur=K46::duration(bytes);
    if(!dur||dur>K46::FaceMs-t.end){
        tape46Free();
        notice(tr("Face C60 pleine : choisir une autre face","C60 side full: choose another side"));
        return false;
    }
    t.length=K46::pack(t.buffer,K46::MaxRecord+1,type,profile,name,source,bytes);
    if(!t.length||!K46::unpack(t.buffer,t.length,t.payload)){
        tape46Free();
        notice(tr("Source non archivable","Source cannot be archived"));
        return false;
    }
    char leaf[112];
    if(!K46::makeLeaf(leaf,sizeof leaf,t.cassette,t.face,t.high+1,t.end,dur,type,name)||!FileBrowser7::join(K46::Root,leaf,t.target,sizeof t.target)){
        tape46Free();
        return false;
    }
    t.revision=revision;
    const uint32_t start=t.end;
    tape46StartAudio();
    t.transport.begin(K46::Motion::Rec,start,start+dur,millis(),t.fast?16u:1u);
    notice(tr("REC - enregistrement virtuel en cours","REC - virtual recording in progress"));
    dirty=true;
    return true;
}
static bool tape46Play(){
    if(!k46||k46->capturedBasic47||tape46Busy()||!tape46Ready()||k46->selected>=k46->rows){
        notice(tr("Choisir un programme sur la bande","Select a program on tape"));
        return false;
    }
    auto& t=*k46;
    const auto& r=t.record[t.selected];
    if(transitionPending50)return false;
    const uint32_t revision=tape46Revision(r.type);
    if(t.confirmOp!=2||t.confirmGeneration!=t.generation||t.confirmRevision!=revision||millis()-t.confirmAt>8000){
        t.confirmOp=2;
        t.confirmGeneration=t.generation;
        t.confirmRevision=revision;
        t.confirmAt=millis();
        notice(r.type==K46::Type::Machine?tr("PLAY : confirmer le remplacement de la RAM","PLAY: confirm RAM replacement"):tr("PLAY : confirmer le remplacement du brouillon","PLAY: confirm draft replacement"));
        dirty=true;
        return true;
    }
    t.confirmOp=0;
    if(!tape46NewBuffer())return false;
    const bool direct=r.legacy&&t.face==0&&tapePath9[0]&&strrchr(tapePath9,'/')&&!strcmp(strrchr(tapePath9,'/')+1,r.leaf);
    if(direct)snprintf(t.target,sizeof t.target,"%s",tapePath9);
    if((!direct&&!FileBrowser7::join(r.legacy?"/MEX68K/tapes/basic":K46::Root,r.leaf,t.target,sizeof t.target))||
    !SafeSD::readText(t.target,t.buffer,K46::MaxRecord+1,t.length)||t.length!=r.bytes){
        tape46Free();
        notice(tr("Lecture cassette impossible / catalogue modifie","Tape read failed / catalog changed"));
        return false;
    }
    if(r.legacy){
        if(!t.length||t.length>=Basic8::Capacity||memchr(t.buffer,0,t.length)||!FileBrowser7::printable(t.buffer,t.length)){
            tape46Free();
            return false;
        }
        t.payload.type=K46::Type::Basic;
        t.payload.text=t.buffer;
        t.payload.size=t.length;
        snprintf(t.payload.name,sizeof t.payload.name,"%.79s",r.title);
    }
    else if(!K46::unpack(t.buffer,t.length,t.payload)||t.payload.type!=r.type||K46::duration(t.payload.size)!=r.length){
        tape46Free();
        notice(tr("Integrite K7 incorrecte - chargement refuse","Bad K7 integrity - load refused"));
        return false;
    }
    t.revision=revision;
    tape46StartAudio();
    t.transport.begin(K46::Motion::Play,r.start,r.start+r.length,millis(),t.fast?16u:1u);
    notice(tr("PLAY - lecture virtuelle en cours","PLAY - virtual playback in progress"));
    dirty=true;
    return true;
}
static bool tape46LoadComplete(){
    auto& t=*k46;
    const auto type=t.payload.type;
    if(transitionPending50){
        tape46Free();
        notice(tr("Lecture annulee : confirmation en cours","Playback cancelled: confirmation pending"));
        return false;
    }
    if(tape46Revision(type)!=t.revision){
        tape46Free();
        notice(tr("Brouillon ou CPU modifie : lecture annulee","Draft or CPU changed: playback cancelled"));
        return false;
    }
    // Copy name/path before setView() cancels the transport. Detach the payload
    // so the view transition cannot free memory while an importer reads it.
    char name[80],path[FileBrowser7::PathSize];
    snprintf(name,sizeof name,"%s",t.payload.name);
    snprintf(path,sizeof path,"%s",t.target);
    char* storage=t.buffer;
    const char* source=t.payload.text;
    const unsigned profile=t.payload.profile;
    t.buffer=nullptr;
    t.length=0;
    t.payload={
    };
    t.transport.stop();
    if(TapeAudio9::dataMode46)TapeAudio9::stop();
    if(type==K46::Type::Machine&&(basicActive()||protectedObject52())){
        const bool tutorPlayback=t.tutorOrigin;
        const bool staged=stageS1951(source,name,!tutorPlayback);
        heap_caps_free(storage);
        if(!staged)return false;
        transitionS19Tutor53=tutorPlayback;
        requestTransition50(Transition50::S19Load);
        if(!transitionPending50){
            releaseS1951();
            return false;
        }
        // Playback did not change RAM; only the subsequent confirmed action may load.
        return true;
    }
    bool ok=false;
    if(type==K46::Type::Basic){
        if(importBasic8(source)){
            basicOpened32(name,path);
            ok=true;
        }
    }
    else if(type==K46::Type::Asm){
        if(importFree(source,name)){
            snprintf(sourceSDPath,sizeof sourceSDPath,"%s",path);
            selectAsmProfile42(profile);
            asm32.stored();
            setView(ASM);
            ok=true;
        }
    }
    else if(ready&&mex_is_stopped()&&srecData&&seen){
        SRecordImage image{
        };
        const char* error=nullptr;
        if(parseSRecord(source,srecData,seen,MEX_ASM_RAM,image,error)&&loadObject52(srecData,seen,image.start-MEX_ASM_BASE+image.size,image.entry)){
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
            setView(t.tutorOrigin?TERM:DEBUG);
            ok=true;
        }
    }
    heap_caps_free(storage);
    if(ok)++t.playSerial;
    notice(ok?(type==K46::Type::Machine?tr("Code machine charge - CPU arrete","Machine code loaded - CPU stopped"):tr("Source ouverte - RAM inchangee","Source opened - RAM unchanged")):tr("Lecture refusee - format non valide","Playback refused - invalid format"));
    return ok;
}
static void tape46Tick(){
    if(!k46)return;
    auto& t=*k46;
    if(view!=TAPE||!powerOn){
        if(tape46Busy())tape46Stop(false);
        return;
    }
    if(t.dialog==4&&millis()-t.helpAt462>=1800u){
        t.helpKey=(t.helpKey+1)%8;
        t.helpAt462=millis();
        t.touchKey=t.helpKey<6?int(t.helpKey):-1;
        t.touchAt=millis();
        dirty=true;
    }
    if(t.refresh&&!tape46Busy()&&!menu&&!slide){
        tape46Refresh();
        return;
    }
    if(t.touchKey>=0&&millis()-t.touchAt>=260u){
        t.touchKey=-1;
        dirty=true;
    }
    if(!tape46Busy())return;
    if(!t.fast&&t.payload.text&&!TapeAudio9::playing&&t.transport.moving()&&tape46Percent()<95u)t.audioUnavailable=true;
    if(!SafeSD::mounted||basicSending||basicWaitTutor38||(ready&&!mex_is_stopped())||(machineSaving52&&!transitionContext52())){
        tape46Stop(false);
        if((t.capturedBasic47&&captureTransition47)||machineSaving52)cancelTransition50();
        notice(tr("Transfert annule - contexte modifie","Transfer cancelled - context changed"));
        return;
    }
    const auto motion=t.transport.motion;
    if(!t.transport.tick(millis()))return;
    t.transport.stop();
    if(TapeAudio9::dataMode46)TapeAudio9::stop();
    if(motion==K46::Motion::Rec){
        // Commit once, only after transport completes; immutable snapshot.
        const bool ok=t.buffer&&SafeSD::saveNewSource(t.target,t.buffer,t.length);
        const auto type=t.payload.type;
        char stored[80],path[FileBrowser7::PathSize];
        snprintf(stored,sizeof stored,"%s",t.payload.name);
        snprintf(path,sizeof path,"%s",t.target);
        if(ok&&tape46Revision(type)==t.revision){
            if(type==K46::Type::Basic&&!t.capturedBasic47)basicOpened32(stored,path);
            else if(type==K46::Type::Asm){
                snprintf(sourceSDPath,sizeof sourceSDPath,"%s",path);
                asm32.stored();
            }
        }
        tape46Free();
        if(ok){
            const uint32_t endOfRecord=t.transport.pos;
            const bool captured=t.capturedBasic47&&type==K46::Type::Basic;
            const bool transition=(captured&&captureTransition47)||(machineSaving52&&type==K46::Type::Machine);
            const bool tutorBack=t.tutorOrigin&&type==K46::Type::Machine;
            const bool back=t.returnAfter&&type!=K46::Type::Machine&&tape46Revision(type)==t.revision;
            if(!tape46TypeVisible(type,t.filter))t.filter=0;
            tape46Refresh(true);
            t.transport.pos=endOfRecord;
            if(transition){
                completeTransition50();
            }
            else if(captured){
                setView(TERM);
                mex_resume();
            }
            else if(tutorBack)setView(machineTapeOrigin52);
            else if(back)setView(type==K46::Type::Basic?BASIC:ASM);
            if(!transition)notice(tr("Enregistrement termine et verifie","Recording completed and verified"));
        }
        else {
            if((t.capturedBasic47&&captureTransition47)||machineSaving52)cancelTransition50();
            notice(tr("Echec SD - programme conserve","SD failure - program retained"));
        }
    }
    else if(motion==K46::Motion::Play){
        tape46LoadComplete();
    }
    else notice(tr("Bande positionnee","Tape positioned"));
    dirty=true;
}
static bool tape46Pause(){
    if(!k46||!tape46Busy())return false;
    auto& t=*k46;
    if(t.transport.motion==K46::Motion::Pause){
        const auto m=t.transport.resume;
        uint32_t position=t.transport.pos,to=t.transport.to;
        uint32_t original=t.transport.from;
        // Preserve the original beginning for accurate audio resume offset.
        if(m==K46::Motion::Rec||m==K46::Motion::Play){
            uint32_t offset=position>=original?position-original:0;
            if(t.payload.size){
                const uint32_t duration=K46::duration(t.payload.size);
                if(to>=duration)offset=position-(to-duration);
            }
            tape46StartAudio(offset);
        }
        t.transport.begin(m,position,to,millis(),t.transport.speed);
        notice(tr("Reprise bande","Tape resumed"));
    }
    else{
        if(t.transport.tick(millis())){
            tape46Tick();
            return true;
        }
        t.transport.resume=t.transport.motion;
        t.transport.motion=K46::Motion::Pause;
        if(TapeAudio9::dataMode46)TapeAudio9::stop();
        notice("PAUSE");
    }
    dirty=true;
    return true;
}
static bool tape46Wind(bool forward){
    if(!k46||tape46Busy()||!tape46Ready())return false;
    auto& t=*k46;
    t.confirmOp=0;
    uint32_t dest=forward?max(t.end,t.transport.pos):0;
    if(dest==t.transport.pos)return true;
    t.transport.begin(forward?K46::Motion::Forward:K46::Motion::Rew,t.transport.pos,dest,millis(),t.fast?64u:32u);
    notice(forward?tr("Avance rapide","Fast forward"):tr("Rembobinage","Rewind"));
    return true;
}
static bool tape46Rename(const char* label){
    if(!k46||!k46->cassette||tape46Busy()||!tape46Ready()||!label||!K46::validLabel(label,strlen(label)))return false;
    char copy[33];
    snprintf(copy,sizeof copy,"%s",label);
    if(!tape46Refresh()||k46->labelRevision>=9999)return false;
    char path[80];
    snprintf(path,sizeof path,"%s/K46L%02u_%04u.TXT",K46::Root,k46->cassette,k46->labelRevision+1);
    if(!SafeSD::saveNewSource(path,copy,strlen(copy))){
        notice(tr("Nom non enregistre - SD","Label not saved - SD"));
        return false;
    }
    k46->dialog=0;
    tape46Refresh();
    notice(tr("Etiquette cassette enregistree","Tape label saved"));
    return true;
}
static void openTape46(bool basic,bool saving){
    if(!tape46Ensure())return;
    if(!SafeSD::mounted){
        notice(tr("Inserez la carte SD","Insert SD card"));
        return;
    }
    setView(TAPE);
    k46->filter=basic?1:2;
    k46->recType=basic?0:1;
    k46->page=0;
    k46->returnAfter=true;
    // Opening legacy data first is allowed; saving always uses a new virtual tape.
    if(!k46->cassette&&(!basic||saving)){
        k46->cassette=1;
        k46->face=1;
    }
    tape46Refresh();
    notice(saving?tr("Appuyer sur REC pour sauvegarder le programme","Press REC to save the program"):tr("Choisir un programme puis PLAY","Choose a program then PLAY"));
}
static void openTutorTape461(bool saving){
    if(!tape46Ensure()||!SafeSD::mounted||!ready||basicActive()||basicSending){
        notice(tr("TUTOR et SD requis","TUTOR and SD required"));
        return;
    }
    if(!mex_is_stopped())mex_pause();
    machineTapeOrigin52=view;
    setView(TAPE);
    k46->tutorOrigin=true;
    k46->returnAfter=true;
    k46->recType=2;
    k46->filter=3;
    k46->page=0;
    k46->manualRange=false;
    k46->recordName[0]=0;
    if(!k46->cassette){
        k46->cassette=1;
        k46->face=1;
    }
    tape46Refresh();
    if(saving){
        if(machineTapeOrigin52==TERM||!tape46KnownObject52())tape46OpenRange();
        else notice(tr("Code machine charge : REC deux fois","Loaded machine code: tap REC twice"));
    }
    else notice(tr("Choisir S19 puis PLAY","Choose S19 then PLAY"));
}
static bool tape46SetName461(const char* name){
    if(!k46||tape46Busy()||!k46->manualRange||!name||!K46::validLabel(name,strlen(name)))return false;
    snprintf(k46->recordName,sizeof k46->recordName,"%s",name);
    k46->confirmOp=0;
    k46->dialog=0;
    dirty=true;
    return true;
}
static bool tape46ToggleProtect461(){
    if(!k46||!k46->cassette||tape46Busy()||!k46->bankKnown)return false;
    auto& t=*k46;
    const unsigned bank=t.cassette-1;
    if(t.bankProtectionUnknown[bank]){
        notice(tr("Protection incertaine : verifier SD","Unknown protection: check SD"));
        return false;
    }
    const bool was=t.bankProtected[bank];
    if(t.confirmOp!=3||t.confirmGeneration!=t.generation||millis()-t.confirmAt>8000u){
        t.confirmOp=3;
        t.confirmGeneration=t.generation;
        t.confirmAt=millis();
        notice(was?tr("Retoucher pour deproteger","Tap again to unlock"):tr("Retoucher pour proteger","Tap again to lock"));
        dirty=true;
        return true;
    }
    if(!tape46Refresh()||!t.bankKnown||t.bankProtectionUnknown[bank]||t.bankProtected[bank]!=was||t.protectRevision[bank]>=9999)return false;
    char path[80];
    snprintf(path,sizeof path,"%s/K46P%02u_%04u.TXT",K46::Root,t.cassette,t.protectRevision[bank]+1);
    const char* data=was?"UNLOCK":"LOCK";
    const bool ok=SafeSD::saveNewSource(path,data,strlen(data));
    tape46Refresh();
    notice(ok?(was?tr("Cassette deprotegee","Tape unlocked"):tr("Cassette protegee","Tape locked")):tr("Protection non modifiee","Protection change failed"));
    dirty=true;
    return ok;
}
static void tape46Help(){
    if(!k46)return;
    if(k46->dialog==4){
        k46->dialog=k46->helpPrevious;
        k46->touchKey=-1;
        dirty=true;
        return;
    }
    if(tape46Busy()||TapeAudio9::playing){
        notice(tr("STOP avant aide cassette","STOP before tape help"));
        return;
    }
    k46->helpPrevious=k46->dialog;
    k46->dialog=4;
    k46->helpKey=0;
    k46->helpAt462=millis();
    dirty=true;
}
static int deckX461(int x){
    return 12+(x-12)*5/4;
}
static int deckY461(int y){
    return 104+(y-170)*5/4;
}
static void tape46Volume(int x){
    x=12+(x-12)*4/5;
    const unsigned volume=unsigned(max(0,min(100,(x-38)*100/69)));
    if(TapeAudio9::volume!=volume){
        TapeAudio9::volume=volume;
        dirty=true;
    }
}
static bool tape46CounterHit461(int x,int y){
    return x>=220&&x<315&&y>=deckY461(294)&&y<deckY461(294)+27;
}
static bool tape46VolumeHit(int x,int y){
    return x>=deckX461(27)&&x<deckX461(119)&&y>=deckY461(326)&&y<deckY461(381);
}
static int tape46Key(int x,int y){
    x=12+(x-12)*4/5;
    y=170+(y-104)*4/5;
    if(x>=121&&x<170&&y>=288&&y<323)return 0;// REC red original key
    if(y>=324&&y<394){
        if(x>=119&&x<155)return 1;
        if(x>=155&&x<193)return 2;
        if(x>=193&&x<245)return 3;
        if(x>=245&&x<281)return 4;
        if(x>=281&&x<330)return 5;
    }
    return -1;
}
static bool tape46CommandKey(int key){
    if(!tape46Ensure())return false;
    k46->touchKey=key;
    k46->touchAt=millis();
    dirty=true;
    // WAV selected by legacy SD file picker: audio-only, never decoded.
    if(k46->wavMode){
        if(key==3){
            TapeAudio9::stop();
            return true;
        }
        if(key==5)return tapePauseFor451()&&tapePlay9();
        if(key==1){
            TapeAudio9::stop();
            return tapePauseFor451()&&tapeSeek15(0);
        }
        if(key==2){
            TapeAudio9::stop();
            return tapePauseFor451()&&tapeSeek15(90);
        }
        return false;
    }
    switch(key){
        case 0:return tape46Record();
        case 1:return tape46Wind(false);
        case 2:return tape46Wind(true);
        case 3:if(machineSaving52||(k46&&k46->capturedBasic47&&captureTransition47)){
            cancelTransition50();
            return true;
        }
        tape46Stop();
        return true;
        case 4:return tape46Pause();
        case 5:return tape46Play();
        default:return false;
    }
}
static const char* tape46MotionName(){
    if(!k46)return "STOP";
    if(k46->wavMode)return TapeAudio9::playing?"PLAY WAV":"STOP WAV";
    switch(k46->transport.motion){
        case K46::Motion::Play:return "PLAY";
        case K46::Motion::Rec:return "REC";
        case K46::Motion::Rew:return "REW";
        case K46::Motion::Forward:return "FF";
        case K46::Motion::Pause:return "PAUSE";
        default:return "STOP";
    }
}
static unsigned tape46Percent(){
    if(!k46||!k46->transport.active())return 0;
    auto& m=k46->transport;
    uint32_t distance=m.from>m.to?m.from-m.to:m.to-m.from;
    if(m.resume==K46::Motion::Rec||m.resume==K46::Motion::Play){
        uint32_t dur=K46::duration(k46->payload.size);
        if(dur)return unsigned(min(uint32_t(100),uint32_t(uint64_t(dur-(m.to-m.pos))*100/dur)));
    }
    return distance?unsigned(uint64_t(m.elapsed)*100/distance):100;
}
static void drawTape46(){
    if(!k46){
        TypeUI::bounded(15,100,760,tr("Catalogue non initialise","Catalog not initialized"),amber,POLICE_22);
        return;
    }
    auto& t=*k46;
    char buf[160];
    snprintf(buf,sizeof buf,"%s: %s",t.cassette?"K7":tr("Archives","Archives"),t.cassette?t.labels[t.cassette-1]:tr("RC45","RC45"));
    button(12,55,326,42,buf,green);
    button(350,55,98,42,"Face A",t.face==1?green:panel);
    button(454,55,98,42,"Face B",t.face==2?green:panel);
    button(558,55,112,42,t.filter==1?"BASIC":t.filter==2?"ASM/S19":t.filter==3?"S19":tr("Tous","All"));
    button(676,55,112,42,t.dialog==4?tr("Fermer","Close"):tr("? Aide","? Help"),rgb(155,102,18));
    // Pixel-identical photographic silhouette. The display's dirty-tile
    // service retains the unchanged background between transport updates.
    for(int y=0;y<Grundig461::H;++y)memcpy(gfx::fb+(Grundig461::Y+y)*800+Grundig461::X,Grundig461::Photo+y*Grundig461::W,Grundig461::W*2);
    rect_arrondi(220,deckY461(294),95,27,3,rgb(20,25,24));
    uint32_t pos=t.wavMode&&TapeAudio9::info.rate?uint32_t(uint64_t(TapeAudio9::frames)*1000/TapeAudio9::info.rate):t.transport.pos;
    snprintf(buf,sizeof buf,"%04lu",(unsigned long)(pos/500u));
    TypeUI::label(221,deckY461(294),93,27,buf,amber,POLICE_22);
    // Moving tape glimpsed through the original window; visual only.
    if(t.transport.moving()||(t.wavMode&&TapeAudio9::playing)){
        unsigned offset=(millis()/65u)%9u;
        rect(deckX461(165),deckY461(240),112,4,rgb(80,52,31));
        for(unsigned i=0;i<10;++i)rect(deckX461(165+int((i*9+offset)%90)),deckY461(240),2,4,rgb(185,141,86));
    }
    // Exact control locations measured on the supplied photo. Small labels
    // improve usability without introducing a second row of software buttons.
    const int keyX[]={
        deckX461(128),deckX461(120),deckX461(155),deckX461(194),deckX461(246),deckX461(282)
    };
    const int keyW[]={
        48,42,46,63,43,58
    };
    const char* keys[]={
        "REC","REW","FF","STOP","II","PLAY"
    };
    int active=-1;
    switch(t.transport.motion){
        case K46::Motion::Rec:active=0;
        break;
        case K46::Motion::Rew:active=1;
        break;
        case K46::Motion::Forward:active=2;
        break;
        case K46::Motion::Pause:active=4;
        break;
        case K46::Motion::Play:active=5;
        break;
        default:break;
    }
    if(t.wavMode&&TapeAudio9::playing)active=5;
    if(t.touchKey>=0&&millis()-t.touchAt<260)active=t.touchKey;
    if(t.dialog==4&&t.helpKey<6)active=int(t.helpKey);
    for(int i=0;i<6;++i){
        const int y=deckY461(i==0?296:331),h=i==0?21:50;
        if(i==0){
            rect_arrondi(keyX[i]+2,y,keyW[i]-4,h,3,rgb(179,31,34));
        }
        if(active==i){
            rect_arrondi(keyX[i]+2,y+5,keyW[i]-4,h-5,3,rgb(22,28,30),145);
            contour_arrondi(keyX[i],y,keyW[i],h,3,2,i==0?red:mint);
        }
        TypeUI::label(keyX[i],deckY461(i==0?294:348),keyW[i],19,keys[i],i==0||active==i?white:black,POLICE_13);
    }
    // The lower physical slider is repurposed as actual speaker volume.
    rect_arrondi(deckX461(34),deckY461(344),99,10,3,rgb(55,58,56));
    int vx=deckX461(38)+int(TapeAudio9::volume)*86/100;
    rect_arrondi(vx-5,deckY461(339),13,24,2,rgb(235,231,211));
    TypeUI::label(deckX461(27),deckY461(362),110,22,"VOL",black,POLICE_16);
    snprintf(buf,sizeof buf,"%u%%",TapeAudio9::volume);
    TypeUI::label(deckX461(27),deckY461(391),110,20,buf,black,POLICE_16);
    rect_arrondi(428,104,360,225,7,panel);
    snprintf(buf,sizeof buf,"%s : %u | Face %c",tr("Programmes","Programs"),unsigned(t.total),t.face==2?'B':'A');
    TypeUI::bounded(438,108,340,buf,mint,POLICE_22);
    for(unsigned i=0;i<K46::Rows;++i){
        const auto& r=t.record[i];
        const int y=140+i*36;
        if(i<t.rows){
            char time[12];
            tape46Time(time,sizeof time,r.start);
            if(i==t.selected)rect_arrondi(433,y,350,34,4,green);
            snprintf(buf,sizeof buf,"%04u %s",r.ordinal,time);
            TypeUI::bounded(438,y+6,110,buf,amber,POLICE_16);
            TypeUI::bounded(548,y+5,178,r.title,white,POLICE_18);
            TypeUI::bounded(730,y+6,51,tape46TypeLabel(r.type),mint,POLICE_16);
        }
        else if(i==0&&t.wavMode)TypeUI::bounded(438,y+5,340,tapePath9,mint,POLICE_16);
        else if(i==0)TypeUI::bounded(438,y+5,340,tr("Cassette vide","Empty tape"),amber,POLICE_16);
    }
    button(428,335,116,33,tr("Debut","First"));
    button(548,335,116,33,tr("Precedent","Previous"),(t.page||t.selected)?blue:panel);
    button(668,335,120,33,tr("Suivant","Next"),(t.page+t.selected+1<t.total)?blue:panel);
    const auto type=tape46RecordType();
    if(type==K46::Type::Machine&&t.manualRange)snprintf(buf,sizeof buf,"REC S19 : %s %04lX-%04lX",t.recordName[0]?t.recordName:"RAM",(unsigned long)t.rangeStart,(unsigned long)t.rangeEnd);
    else snprintf(buf,sizeof buf,"REC %s : %.58s",tape46TypeLabel(type),tape46SourceName(type));
    button(428,373,360,34,buf,blue);
    char time[16];
    tape46Time(time,sizeof time,pos);
    snprintf(buf,sizeof buf,"%s | %s / 30:00",tape46Busy()?tape46MotionName():tr("Pret","Ready"),time);
    TypeUI::bounded(428,410,360,buf,t.transport.motion==K46::Motion::Rec?amber:mint,POLICE_16);
    rect_arrondi(428,433,360,10,3,rgb(8,21,30));
    if(tape46Busy())rect(430,435,int(tape46Percent())*356/100,6,t.transport.resume==K46::Motion::Rec?red:green);
    else rect(430,435,int(uint64_t(min(pos,K46::FaceMs))*356/K46::FaceMs),6,green);

    if(t.dialog==4){
        const char* khelp[]={
            tr("REC : enregistrer","REC: record"),tr("REW : rembobiner","REW: rewind"),tr("FF : avancer","FF: fast forward"),tr("STOP : arreter","STOP: stop"),tr("PAUSE : suspendre","PAUSE: suspend"),tr("PLAY : charger","PLAY: load"),tr("VOL : regler le son","VOL: adjust sound"),tr("Compteur : position bande","Counter: tape position")
        };
        // A single caption in the wood area, above the active controls.
        rect_arrondi(22,144,390,38,5,studioDark);
        TypeUI::label(22,144,390,38,khelp[t.helpKey],amber,POLICE_18);
        const int ax[]={
            deckX461(146),deckX461(137),deckX461(173),deckX461(219),deckX461(263),deckX461(305),deckX461(75),268
        };
        const int ay=deckY461(t.helpKey==0||t.helpKey==7?296:t.helpKey==6?344:331);
        rect(ax[t.helpKey]-2,ay-18,4,13,amber);
        for(int j=0;j<7;++j)rect(ax[t.helpKey]-j,ay-4-j,2*j+1,1,amber);
        button(12,414,407,30,tr("Fermer la demonstration","Close demonstration"),green);
        return;
    }
    if(t.dialog){
        rect_arrondi(70,80,660,362,9,studioDark);
        rect_arrondi(70,80,660,40,9,blue);
        TypeUI::label(70,80,660,40,t.dialog==1?tr("Choisir une cassette","Choose a tape"):t.dialog==2?tr("Nom de la cassette","Tape label"):t.dialog==6?tr("Nom du programme S19","S19 program name"):tr("Code machine - plage RAM","Machine code - RAM range"),white,POLICE_22);
        if(t.dialog==1){
            for(unsigned i=0;i<K46::Count;++i){
                char label[90];
                unsigned a=t.bankCounts[i][0],b=t.bankCounts[i][1];
                if(t.bankKnown)snprintf(label,sizeof label,"%.16s | A:%u B:%u%s",t.labels[i],a,b,t.bankProtectionUnknown[i]?" ?":t.bankProtected[i]?" P":"");
                else snprintf(label,sizeof label,"%.25s | ?",t.labels[i]);
                button(84+(i%2)*320,128+(i/2)*49,310,43,label,t.cassette==i+1?green:(!t.bankKnown?blue:t.bankProtected[i]?rgb(120,80,30):a+b?rgb(28,110,93):blue));
            }
            button(84,326,310,40,tr("Archives RC45","RC45 archives"));
            button(404,326,310,40,tr("Renommer la cassette","Rename tape"),t.cassette?blue:panel);
            button(84,378,310,45,tr("Annuler","Cancel"));
            button(404,378,310,45,tr("Fichiers SD / WAV","SD / WAV files"));
        }
        else if(t.dialog==2||t.dialog==6){
            rect_arrondi(86,130,628,44,5,panel);
            TypeUI::bounded(96,139,608,t.labelInput,amber,POLICE_22);
            const char* alphabet="1234567890QWERTYUIOPASDFGHJKL-ZXCVBNM_";
            for(unsigned i=0;i<strlen(alphabet);++i){
                char c[2]={
                    alphabet[i],0
                };
                button(86+(i%10)*63,181+(i/10)*42,59,38,c);
            }
            button(86,353,150,44,tr("Espace","Space"));
            button(241,353,150,44,tr("Effacer","Delete"));
            button(396,353,150,44,tr("Annuler","Cancel"));
            button(551,353,163,44,tr("Valider","Save"),green);
            TypeUI::bounded(86,403,620,t.dialog==6?tr("Nom du code machine - extension .S19 automatique","Machine code name - .S19 extension automatic"):tr("Etiquette SD - ancienne etiquette conservee","SD label - old label retained"),mint,POLICE_16);
        }
        else if(t.dialog==5){
            TypeUI::label(80,82,640,35,t.labels[t.cassette-1],white,POLICE_22);
            char fa[30],fb[30];
            snprintf(fa,sizeof fa,"Face A (%u)",t.bankCounts[t.cassette-1][0]);
            snprintf(fb,sizeof fb,"Face B (%u)",t.bankCounts[t.cassette-1][1]);
            button(86,128,305,36,fa,t.face==1?green:blue);
            button(404,128,310,36,fb,t.face==2?green:blue);
            for(unsigned i=0;i<t.rows;++i){
                char row[130];
                snprintf(row,sizeof row,"%04u  %.80s  [%s]",t.record[i].ordinal,t.record[i].title,tape46TypeLabel(t.record[i].type));
                button(86,171+i*34,628,31,row,i==t.selected?green:blue);
            }
            if(!t.rows)TypeUI::bounded(86,190,628,t.catalogOK?tr("Face vide","Empty side"):tr("Catalogue a verifier","Check catalog"),mint,POLICE_20);
            button(86,345,200,34,tr("Precedents","Previous"));
            button(292,345,200,34,tr("Suivants","Next"));
            button(498,345,216,34,tr("Autre cassette","Other tape"));
            button(86,388,385,40,tr("Utiliser cette cassette","Use this tape"),green);
            button(477,388,237,40,t.bankProtected[t.cassette-1]?tr("Deproteger","Unlock"):tr("Proteger","Lock"),t.bankProtectionUnknown[t.cassette-1]?panel:blue);
        }
        else{
            const char* labels[]={
                tr("Debut","Start"),tr("Fin incluse","End inclusive"),tr("Entree","Entry")
            };
            for(unsigned i=0;i<3;++i){
                const int x=86+i*210;
                TypeUI::bounded(x,130,200,labels[i],mint,POLICE_16);
                button(x,151,200,43,t.rangeInput[i],t.rangeField==i?green:blue);
            }
            const char* digits="0123456789ABCDEF";
            for(unsigned i=0;i<16;++i){
                char c[2]={
                    digits[i],0
                };
                button(86+(i%8)*79,207+(i/8)*48,73,43,c);
            }
            button(86,309,151,40,tr("Effacer","Clear"));
            button(245,309,151,40,tr("Carte ASM","ASM map"));
            button(404,309,151,40,tr("Annuler","Cancel"));
            button(563,309,151,40,tr("Valider","Apply"),green);
            TypeUI::bounded(86,365,628,tr("0900-7FFF ; entree paire dans la zone.","0900-7FFF; even entry inside range."),mint,POLICE_18);
            TypeUI::bounded(86,398,628,tr("Lecture RAM sans effets de bord. Aucun changement CPU.","Side-effect-free RAM reads. CPU unchanged."),amber,POLICE_16);
        }
    }
}
static void tapTape46(int x,int y){
    if(!tape46Ensure())return;
    auto& t=*k46;
    if(t.dialog==5){
        if(y>=128&&y<164){
            tape46ChangeFace(x<400?1:2);
            t.dialog=5;
        }
        else if(y>=171&&y<341){
            unsigned i=(y-171)/34;
            if(i<t.rows){
                t.selected=i;
                t.transport.pos=t.record[i].start;
                t.confirmOp=0;
            }
        }
        else if(y>=345&&y<379){
            if(x>=498){
                t.dialog=1;
                t.filter=t.previewFilter;
                tape46Refresh();
            }
            else {
                if(x<292)t.page=t.page>=K46::Rows?t.page-K46::Rows:0;
                else if(t.page+K46::Rows<t.total)t.page+=K46::Rows;
                tape46Refresh();
                t.dialog=5;
            }
        }
        else if(y>=388&&y<428){
            if(x<477)t.dialog=0;
            else{
                tape46ToggleProtect461();
                t.dialog=5;
            }
        }
        dirty=true;
        return;
    }
    if(t.dialog==4){
        int key=tape46Key(x,y);
        if(key>=0){
            t.helpKey=unsigned(key);
            t.touchKey=key;
            t.touchAt=millis();
        }
        else if(tape46VolumeHit(x,y))t.helpKey=6;
        else if(tape46CounterHit461(x,y))t.helpKey=7;
        else if((x>=676&&y>=55&&y<97)||(x>=12&&x<419&&y>=414&&y<444)){
            t.dialog=t.helpPrevious;
            t.touchKey=-1;
        }
        t.helpAt462=millis();
        dirty=true;
        return;
    }
    if(t.dialog==1){
        if(y>=128&&y<324&&x>=84&&x<714){
            unsigned i=unsigned((y-128)/49)*2+(x>=404);
            if(i<K46::Count){
                t.previewFilter=t.filter;
                t.filter=0;
                if(tape46SelectCassette(i+1))t.dialog=5;
                else t.filter=t.previewFilter;
            }
        }
        else if(y>=326&&y<366){
            if(x<394)tape46SelectCassette(0);
            else if(t.cassette){
                t.dialog=2;
                snprintf(t.labelInput,sizeof t.labelInput,"%s",t.labels[t.cassette-1]);
            }
        }
        else if(y>=378&&y<423){
            if(x<394)t.dialog=0;
            else {
                t.dialog=0;
                setView(FILES);
                fileRoot(3);
            }
        }
        return;
    }
    if(t.dialog==2||t.dialog==6){
        size_t n=strlen(t.labelInput);
        if(x>=86&&x<714&&y>=181&&y<349&&(x-86)%63<59&&(y-181)%42<38){
            unsigned i=unsigned((y-181)/42)*10+unsigned((x-86)/63);
            const char* alphabet="1234567890QWERTYUIOPASDFGHJKL-ZXCVBNM_";
            if(i<strlen(alphabet)&&n<32){
                t.labelInput[n]=alphabet[i];
                t.labelInput[n+1]=0;
            }
        }
        else if(y>=353&&y<397){
            if(x>=86&&x<236){
                if(n<32){
                    t.labelInput[n]=' ';
                    t.labelInput[n+1]=0;
                }
            }
            else if(x>=241&&x<391){
                if(n)t.labelInput[n-1]=0;
            }
            else if(x>=396&&x<546)t.dialog=t.dialog==6?0:1;
            else if(x>=551&&x<714){
                if(t.dialog==6)tape46SetName461(t.labelInput);
                else tape46Rename(t.labelInput);
            }
        }
        return;
    }
    if(t.dialog==3){
        if(x>=86&&x<716&&y>=151&&y<194){
            t.rangeField=unsigned((x-86)/210);
            return;
        }
        if(x>=86&&x<718&&y>=207&&y<303){
            unsigned i=unsigned((y-207)/48)*8+unsigned((x-86)/79);
            char* input=t.rangeInput[t.rangeField];
            if(i<16){
                size_t n=strlen(input);
                if(n>=4)n=0;
                input[n]="0123456789ABCDEF"[i];
                input[n+1]=0;
            }
            return;
        }
        if(y>=309&&y<349){
            if(x<237)t.rangeInput[t.rangeField][0]=0;
            else if(x<396){
                t.manualRange=false;
                t.dialog=0;
                t.confirmOp=0;
            }
            else if(x<555)t.dialog=0;
            else {
                uint32_t a=0,b=0,c=0;
                if(strlen(t.rangeInput[0])&&strlen(t.rangeInput[1])&&strlen(t.rangeInput[2])&&K46::number(t.rangeInput[0],strlen(t.rangeInput[0]),16,a)&&K46::number(t.rangeInput[1],strlen(t.rangeInput[1]),16,b)&&K46::number(t.rangeInput[2],strlen(t.rangeInput[2]),16,c)){
                    if(tape46SetRange(a,b,c)&&t.tutorOrigin){
                        t.dialog=6;
                        snprintf(t.labelInput,sizeof t.labelInput,"RAM_%04lX",(unsigned long)t.rangeStart);
                    }
                }
            }
        }
        dirty=true;
        return;
    }

    if(tape46VolumeHit(x,y)){
        tape46Volume(x);
        return;
    }
    int key=tape46Key(x,y);
    if(key>=0){
        tape46CommandKey(key);
        return;
    }
    if(tape46Busy())return;
    if(y>=55&&y<97){
        if(x<338){
            t.dialog=1;
            t.confirmOp=0;
        }
        else if(x<448)tape46ChangeFace(1);
        else if(x<552)tape46ChangeFace(2);
        else if(x<670){
            t.filter=(t.filter+1)%4;
            t.page=0;
            tape46Refresh();
        }
        else {
            tape46Help();
        }
    }
    else if(x>=428&&y>=140&&y<320)tape46SelectRow(unsigned((y-140)/36));
    else if(x>=428&&y>=335&&y<368)tape46Page(x<544?0:x<664?-1:1);
    else if(x>=428&&y>=373&&y<407&&!t.capturedBasic47&&!machineSaving52){
        t.recType=(t.recType+1)%3;
        t.confirmOp=0;
        if(t.recType==2)tape46OpenRange();
    }
    dirty=true;
}

// Direct SD fallback selection (legacy BAS or audio-only WAV).
static void tape46External(const char* path){
    if(!tape46Ensure()||!path)return;
    tape46Stop(false);
    auto& t=*k46;
    t.refresh=false;
    t.page=t.selected=t.rows=t.total=0;
    t.cassette=0;
    t.filter=0;
    t.face=0;
    t.transport.pos=0;
    t.wavMode=FileBrowser7::kind(path)==FileBrowser7::Wav;
    if(t.wavMode){
        tape46Ready();
        tapeSeek15(0);
        dirty=true;
        return;
    }
    const char* leaf=strrchr(path,'/');
    if(!leaf||!textBuffer)return;
    ++leaf;
    size_t n=0;
    if(!SafeSD::readText(path,textBuffer,128*1024,n)||!n||n>=Basic8::Capacity)return;
    auto& r=t.record[0];
    r={
    };
    r.legacy=true;
    r.bytes=n;
    r.length=K46::duration(n);
    r.type=K46::Type::Basic;
    snprintf(r.leaf,sizeof r.leaf,"%s",leaf);
    snprintf(r.title,sizeof r.title,"%.79s",leaf);
    t.rows=t.total=1;
    t.catalogOK=true;
    ++t.generation;
    dirty=true;
}

// Read-only guide available from every contextual Help screen.
static unsigned demoTapeKey461=0;
static void drawTapeGuide461(){
    TypeUI::bounded(22,82,630,tr("Processus de sauvegarde / lecture K7","Tape save / load workflow"),mint,POLICE_22);
    for(int y=0;y<Grundig461::H;++y)memcpy(gfx::fb+(Grundig461::Y+y)*800+Grundig461::X,Grundig461::Photo+y*Grundig461::W,Grundig461::W*2);
    const int ax[]={
        deckX461(146),deckX461(137),deckX461(173),deckX461(219),deckX461(263),deckX461(305),deckX461(75),268
    };
    const char* names[]={
        "REC","REW","FF","STOP","II","PLAY","VOL","0000"
    };
    const char* desc[]={
        tr("Enregistrer la source ou la RAM","Record the source or RAM"),tr("Revenir en arriere","Rewind"),tr("Avancer sur la bande","Fast forward"),tr("Annuler un transfert incomplet","Cancel incomplete transfer"),tr("Suspendre / reprendre","Pause / resume"),tr("Charger le programme choisi","Load selected program"),tr("VOL : volume du haut-parleur","VOL: speaker volume"),tr("Compteur : position simulee","Counter: simulated position")
    };
    for(unsigned i=0;i<8;++i){
        int ay=deckY461(i==0||i==7?296:i==6?344:331);
        rect(ax[i]-2,ay-18,4,14,i==demoTapeKey461?amber:mint);
        for(int j=0;j<7;++j)rect(ax[i]-j,ay-4-j,2*j+1,1,i==demoTapeKey461?amber:mint);
        if(i==7)rect_arrondi(220,ay-2,95,27,3,rgb(20,25,24));
        TypeUI::label(i==7?220:ax[i]-23,ay+3,i==7?95:46,19,names[i],i==0||i==7?white:black,POLICE_13);
    }
    TypeUI::bounded(428,130,350,tr("Touchez une touche : demonstration","Tap a key: demonstration"),amber,POLICE_18);
    TypeUI::bounded(428,158,350,desc[demoTapeKey461],mint,POLICE_18);
    TypeUI::bounded(428,200,350,tr("BASIC / ASM : source du document","BASIC / ASM: document source"),white,POLICE_16);
    TypeUI::bounded(428,225,350,tr("TUTOR : plage RAM au format S19","TUTOR: RAM range as S19"),white,POLICE_16);
    TypeUI::bounded(428,255,350,tr("Sauver > cassette/face > REC x2","Save > tape/side > REC twice"),white,POLICE_18);
    TypeUI::bounded(428,285,350,tr("Ouvrir > programme > PLAY x2","Open > program > PLAY twice"),white,POLICE_18);
    TypeUI::bounded(428,315,350,tr("Verification SD puis retour au studio","SD verification then return to studio"),white,POLICE_16);
    TypeUI::bounded(428,345,350,tr("Simulation moderne, pas PORT 4","Modern simulation, not PORT 4"),amber,POLICE_16);
    button(428,385,350,44,tr("Retour a l'aide","Back to help"),green);
}
static void tapTapeGuide461(int x,int y){
    const int key=tape46Key(x,y);
    if(key>=0)demoTapeKey461=unsigned(key);
    else if(tape46VolumeHit(x,y))demoTapeKey461=6;
    else if(tape46CounterHit461(x,y))demoTapeKey461=7;
    else if(x>=428&&y>=385&&y<429)editKind=EDIT_HELP;
    dirty=true;
}
