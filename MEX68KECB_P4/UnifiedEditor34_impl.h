// Shared editing presentation and hit testing, independent of BASIC/ASM execution.
#include "VintageKeys31.h"
enum class EditorAction34 {
    None, New, Open, Save, Examples, Advanced, Build, Load, Run, Debug };
bool editorMenu34=false, editorContext34=false;
// four distinct native ASM operations. BASIC keeps its three actions.
static constexpr int asmFooterWidths54[]={
    184,184,202,202
};
using EditorChange34=void(*)(bool);
const char* const editorWordsBasic34[]={
    "PRINT ","FOR ","NEXT ","GOTO ","IF ","THEN ","INPUT ","REM ","END","LET "
};
const char* const editorWordsAsm34[]={
    "ORG ","EQU ","DC.W ","DS.B ","MOVE ","JMP ","BRA ","JSR ","RTS","STOP ","\t","#","D0","A0","(A0)","(A7)","MOVEQ ","ADDQ ","NOP","DBRA "
};
// Page 0/1/2 = ABC/SYM/abc, page 3 = optional language-specific words.
unsigned editorPage34(const FreeTextEditor& e){
    return e.symbols?(e.lower?3u:1u):(e.lower?2u:0u);
}
void editorSetPage34(FreeTextEditor& e,unsigned p){
    e.symbols=p==1||p==3;
    e.lower=p>=2;
}
const char* editorKey34(const FreeTextEditor& e,bool basic,unsigned i,char (&buf)[2]){
    const unsigned p=editorPage34(e);
    if(p==3){
        if(basic)return i<10?editorWordsBasic34[i]:"";
        return i<20?editorWordsAsm34[i]:"";
    }
    // The usual assembler punctuation is on the primary page. Both alpha
    // pages retain digits and punctuation; only alphabetic case changes.
    const char* primary=basic?Vintage31::Basic:"1234567890QWERTYUIOPASDFGHJKL,ZXCVBNM#$.";
    if(p==1)buf[0]=Vintage31::key(basic,1,i);
    else{
        buf[0]=i<strlen(primary)?primary[i]:0;
        if(p==2&&buf[0]>='A'&&buf[0]<='Z')buf[0]+=32;
    }
    buf[1]=0;
    return buf;
}
const char* editorMenuLabel34(unsigned i){
    const char* labels[]={
        tr("Selectionner","Select"),tr("Copier","Copy"),tr("Couper","Cut"),tr("Coller","Paste"),tr("Annuler","Undo"),tr("Retablir","Redo"),tr("Texte -","Text -"),tr("Texte +","Text +"),tr("Mots-cles","Keywords"),tr("Debut ligne","Line start"),tr("Fin ligne","Line end"),tr("Autres actions","More actions")
    };
    return labels[i];
}
void drawUnified34(FreeTextEditor& e,bool basic,unsigned pcLine,unsigned errorLine){
    using namespace EditorLayout34;
    const char* file[]={
        tr("Nouveau","New"),tr("Ouvrir","Open"),tr("Sauver","Save"),tr("Exemples","Examples"),e.keyboard?tr("Masquer","Hide"):tr("Clavier","Keyboard"),"..."
    };
    if(editorContext34){
        const char* actions[]={
            tr("Copier","Copy"),tr("Couper","Cut"),tr("Coller","Paste"),tr("Fermer","Close")
        };
        for(int i=0;i<4;++i)studioBtn(14+i*193,77,187,46,actions[i]);
    }
    else for(int i=0;i<6;++i)studioBtn(File60[i].x,77,File60[i].w,46,file[i],i==4&&e.keyboard?green:blue);
    const int end=bottom(e.keyboard), pitch=editorPitch34(e), cell=editorCell34(e);
    const unsigned visible=editorVisible34(e), cols=editorCols34(e);
    rect_arrondi(X,Top,Right-X,end-Top,5,studioDark);
    const auto& font=editorFont34(e);
    size_t a=e.rowStart(e.top);
    char num[24];
    decoupe(X,Top,Right,end);
    for(unsigned i=0;i<visible&&e.top+i<e.rows();++i){
        const size_t z=EditorRC1::end(e.draft.text,a);
        const int y=Top+i*pitch;
        const unsigned row=e.top+i+1;
        if((e.draft.cursor>=a&&e.draft.cursor<=z)||row==errorLine||row==pcLine)
        rect(X+5,y,Right-X-5,pitch,row==errorLine?red:row==pcLine?green:panel);
        snprintf(num,sizeof num,"%u",row);
        texte(22,y,num,POLICE_13,muted);
        unsigned col=0;
        for(size_t j=a;j<=z;++j){
            const unsigned w=j<z?EditorRC1::advance(e.draft.text[j],col):1;
            const int x=TextX+(int(col)-int(e.left))*cell;
            if(col+w>e.left&&col<e.left+cols&&x>=TextX){
                if(j>=e.lo()&&j<e.hi())rect(x,y,int(w)*cell,pitch,blue);
                if(j<z&&e.draft.text[j]!='\t'){
                    char c[2]={
                        e.draft.text[j],0
                    };
                    texte(x,y,c,font,mint);
                }
                if(j==e.draft.cursor)rect(x,y+1,2,pitch-2,amber);
            }
            col+=w;
            if(col>=e.left+cols&&j<z)break;
        }
        a=z+(e.draft.text[z]=='\n');
    }
    sans_decoupe();
    unsigned last=e.rows()>visible?e.rows()-visible:0;
    if(last){
        const unsigned track=end-Top,thumb=max(8u,track*visible/e.rows());
        rect(X,Top,4,track,panel);
        rect(X,Top+(track-thumb)*min(e.top,last)/last,4,thumb,green);
    }
    if(e.keyboard){
        for(unsigned i=0;i<40;++i){
            char k[2];
            const char* key=editorKey34(e,basic,i,k);
            if(*key)studioBtn(X+(i%10)*78,KeyTop+(i/10)*KeyPitch,74,KeyHeight,!strcmp(key,"\t")?"TAB":key);
        }
        const unsigned page=editorPage34(e);
        const char* actions[]={
            page==0?"SYM":page==1?"abc":"ABC","<",">",tr("Annul.","Undo"),tr("Retabl.","Redo"),"SP",tr("Effacer","Delete"),tr("Entree","Enter"),tr("Masquer","Hide")
        };
        for(int i=0;i<9;++i)studioBtn(Action60[i].x,Footer,Action60[i].w,47,actions[i],i==7?green:(i==3&&!e.history.canUndo())||(i==4&&!e.history.canRedo())?panel:blue);
    }
    else{
        if(basic){
            const char* work[]={
                tr("Verifier","Check"),tr("Executer","Run"),tr("Terminal","Terminal")
            };
            const int width=772/3;
            for(int i=0;i<3;++i)studioBtn(X+i*width,Footer,width-6,47,work[i],i==1?green:blue);
        }
        else{
            const char* work[]={
                tr("Assembler","Assemble"),tr("Charger","Load"),tr("Executer","Run"),tr("Deboguer","Debug")
            };
            int left=X;
            for(int i=0;i<4;++i){
                const int width=asmFooterWidths54[i];
                studioBtn(left,Footer,width-6,47,work[i],i==2?green:blue);
                left+=width;
            }
        }
    }
    if(editorMenu34){
        rect(10,126,784,319,studioDark);
        TypeUI::label(24,129,746,38,tr("Edition","Edit"),mint,POLICE_22);
        for(unsigned i=0;i<12;++i)studioBtn(24+(i%3)*250,174+(i/3)*53,242,48,editorMenuLabel34(i));
        studioBtn(274,392,242,47,tr("Fermer","Close"));
    }
}
void editorTouch34(FreeTextEditor& e,int x,int y,bool longPress=false){
    using namespace EditorLayout34;
    unsigned r=e.top+unsigned((y-Top)/editorPitch34(e));
    r=min(r,e.rows()-1);
    const bool extending=e.extendSelection;
    if(!extending){
        e.draft.mark=false;
        e.draft.anchor=e.draft.cursor;
    }
    e.go(r,x<TextX?0:e.left+unsigned((x-TextX+editorCell34(e)/2)/editorCell34(e)));
    if(longPress){
        size_t a=e.draft.cursor,b=a;
        auto word=[](char c){
            return c&&c!=' '&&c!='\n'&&c!='\t';
        };
        while(a&&word(e.draft.text[a-1]))--a;
        while(word(e.draft.text[b]))++b;
        e.draft.anchor=a;
        e.draft.cursor=b;
        e.draft.mark=true;
        e.extendSelection=false;
        editorContext34=true;
    }
    if(extending){
        e.extendSelection=false;
        editorContext34=true;
    }
    else if(!longPress)editorContext34=false;
    e.keyboard=true;
    editorReveal34(e);
}
void editorSelect34(FreeTextEditor& e){
    e.draft.anchor=e.draft.cursor;
    e.draft.mark=true;
    e.extendSelection=true;
    e.keyboard=true;
    editorReveal34(e);
}
void editorClearSelection34(FreeTextEditor& e){
    e.draft.mark=false;
    e.draft.anchor=e.draft.cursor;
    e.extendSelection=false;
    editorContext34=false;
}
EditorAction34 tapUnified34(FreeTextEditor& e,bool basic,int x,int y,EditorChange34 changed){
    using namespace EditorLayout34;
    using A=EditorAction34;
    if(editorMenu34){
        if(studioHit(x,y,274,392,242,47)){
            editorMenu34=false;
            return A::None;
        }
        for(unsigned i=0;i<12;++i)if(studioHit(x,y,24+(i%3)*250,174+(i/3)*53,242,48)){
            editorMenu34=false;
            switch(i){
                case 0:editorSelect34(e);
                break;
                case 1:notice(e.copy()?tr("Copie","Copied"):tr("Selection requise","Select text first"));
                break;
                case 2:changed(e.cut());
                break;
                case 3:changed(e.paste());
                break;
                case 4:changed(e.undo());
                break;
                case 5:changed(e.redo());
                break;
                case 6:editorZoom34(e,-1);
                break;
                case 7:editorZoom34(e,1);
                break;
                case 8:editorSetPage34(e,3);
                e.keyboard=true;
                break;
                case 9:e.move(EditorRC1::start(e.draft.text,e.draft.cursor));
                break;
                case 10:e.move(EditorRC1::end(e.draft.text,e.draft.cursor));
                break;
                case 11:return A::Advanced;
            }
            editorReveal34(e);
            return A::None;
        }
        return A::None;
    }
    if(editorContext34&&y>=77&&y<123){
        for(int i=0;i<4;++i)if(studioHit(x,y,14+i*193,77,187,46)){
            if(i==0){
                notice(e.copy()?tr("Copie","Copied"):tr("Selection requise","Select text first"));
                editorClearSelection34(e);
            }
            else if(i==1){
                changed(e.cut());
                editorClearSelection34(e);
            }
            else if(i==2){
                changed(e.paste());
                editorClearSelection34(e);
            }
            else editorClearSelection34(e);
            editorReveal34(e);
            break;
        }
        return A::None;
    }
    if(y>=77&&y<123){
        const int i=hit60(File60,6,x);
        if(i==4){
            e.keyboard=!e.keyboard;
            editorReveal34(e);
            return A::None;
        }
        if(i==5){
            editorMenu34=true;
            return A::None;
        }
        if(i>=0){
            const A ops[]={
                A::New,A::Open,A::Save,A::Examples
            };
            e.keyboard=false;
            editorClearSelection34(e);
            return ops[i];
        }
    }
    if(textHit(x,y,e.keyboard)){
        editorTouch34(e,x,y);
        return A::None;
    }
    if(e.keyboard){
        int i=keyHit(x,y);
        if(i>=0){
            char k[2];
            const char* key=editorKey34(e,basic,unsigned(i),k);
            if(*key){
                changed(e.insert(key));
                editorContext34=false;
            }
            return A::None;
        }
        if(y>=Footer&&y<Bottom){
            switch(hit60(Action60,9,x)){
                case 0:{
                    const unsigned p=editorPage34(e);
                    editorSetPage34(e,p==0?1:p==1?2:0);
                    break;
                }
                case 1:if(e.draft.cursor)e.move(e.draft.cursor-1);
                break;
                case 2:e.move(e.draft.cursor+1);
                break;
                case 3:changed(e.undo());
                editorContext34=false;
                break;
                case 4:changed(e.redo());
                editorContext34=false;
                break;
                case 5:changed(e.insert(" "));
                editorContext34=false;
                break;
                case 6:changed(e.backspace());
                editorContext34=false;
                break;
                case 7:changed(e.insert("\n"));
                editorContext34=false;
                break;
                case 8:e.keyboard=false;
                editorSetPage34(e,0);
                editorClearSelection34(e);
                break;
            }
            editorReveal34(e);
        }
        return A::None;
    }
    if(basic){
        const int width=772/3;
        for(int i=0;i<3;++i)if(studioHit(x,y,X+i*width,Footer,width-6,47)){
            const A ops[]={
                A::Build,A::Run,A::Debug
            };
            return ops[i];
        }
    }
    else{
        int left=X;
        for(int i=0;i<4;++i){
            const int width=asmFooterWidths54[i];
            if(studioHit(x,y,left,Footer,width-6,47)){
                const A ops[]={
                    A::Build,A::Load,A::Run,A::Debug
                };
                return ops[i];
            }
            left+=width;
        }
    }
    return A::None;
}
