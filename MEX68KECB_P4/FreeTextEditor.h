#pragma once
#include <stddef.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include "DraftHistory.h"
#include "EditorRC1.h"
// Allocate this editor in PSRAM, never on loopTask's stack.
class FreeTextEditor {
    public:
    static constexpr unsigned Capacity=8192;
    struct Snapshot {
        char text[Capacity+1]{
        };
        char name[80]="programme.asm";
        size_t cursor=0,anchor=0;
        bool mark=false;
    };
    Snapshot draft;
    unsigned zoom=2, top=0, left=0;
    bool keyboard=false, symbols=false, lower=false;
    unsigned limit=Capacity;
    bool allowTab=true;
    bool extendSelection=false;
    char clipboard[Capacity+1]{
    };
    DraftHistory<Snapshot> history;
    static bool valid(const char* s){
        if(!s)return false;
        size_t n=0;
        for(;*s;s++,n++){
            unsigned char c=*s;
            if(n>=Capacity||((c<32&&c!='\n'&&c!='\t'&&c!='\r')||c>=127))return false;
        }
        return true;
    }
    bool assign(const char* s,const char* name){
        if(!valid(s)||strlen(s)>limit||(!allowTab&&strchr(s,'\t')))return false;
        history.checkpoint(draft);
        size_t j=0;
        for(size_t i=0;s[i];i++){
            if(s[i]=='\r'){
                if(s[i+1]=='\n')continue;
                draft.text[j++]='\n';
            }
            else draft.text[j++]=s[i];
        }
        draft.text[j]=0;
        snprintf(draft.name,sizeof draft.name,"%s",name?name:"programme.asm");
        draft.cursor=draft.anchor=0;
        draft.mark=false;
        extendSelection=false;
        top=left=0;
        return true;
    }
    size_t length() const{
        return strlen(draft.text);
    }
    size_t lo() const{
        return draft.mark&&draft.anchor<draft.cursor?draft.anchor:draft.cursor;
    }
    size_t hi() const{
        return draft.mark&&draft.anchor>draft.cursor?draft.anchor:draft.cursor;
    }
    void move(size_t p){
        draft.cursor=p>length()?length():p;
        if(!draft.mark)draft.anchor=draft.cursor;
    }
    void mark(){
        if(draft.mark){
            draft.mark=false;
            draft.anchor=draft.cursor;
        }
        else{
            draft.mark=true;
            draft.anchor=draft.cursor;
        }
    }
    bool replace(size_t a,size_t b,const char* s){
        size_t n=length(),k=strlen(s);
        if(a>b||b>n||!valid(s)||n-(b-a)>limit||k>limit-(n-(b-a))||(!allowTab&&strchr(s,'\t')))return false;
        if(a==b&&!k)return false;
        history.checkpoint(draft);
        memmove(draft.text+a+k,draft.text+b,n-b+1);
        memcpy(draft.text+a,s,k);
        draft.cursor=draft.anchor=a+k;
        draft.mark=false;
        extendSelection=false;
        return true;
    }
    bool insert(const char*s){
        return replace(lo(),hi(),s);
    }
    bool backspace(){
        size_t a=lo(),b=hi();
        if(a==b){
            if(!a)return false;
            --a;
        }
        return replace(a,b,"");
    }
    bool del(){
        size_t a=lo(),b=hi();
        if(a==b){
            if(b>=length())return false;
            ++b;
        }
        return replace(a,b,"");
    }
    bool copy(){
        size_t a=lo(),b=hi();
        if(a==b)return false;
        memcpy(clipboard,draft.text+a,b-a);
        clipboard[b-a]=0;
        return true;
    }
    bool cut(){
        return copy()&&replace(lo(),hi(),"");
    }
    bool paste(){
        return clipboard[0]&&insert(clipboard);
    }
    bool undo(){
        bool ok=history.undo(draft);
        if(ok)top=left=0;
        return ok;
    }
    bool redo(){
        bool ok=history.redo(draft);
        if(ok)top=left=0;
        return ok;
    }
    // ASCII search; each replacement is one undo operation.
    static bool match(const char* a,const char* b,size_t n,bool exact){
        for(size_t i=0;i<n;i++){
            unsigned char x=a[i],y=b[i];
            if(!exact){
                if(x>='A'&&x<='Z')x+=32;
                if(y>='A'&&y<='Z')y+=32;
            }
            if(x!=y)return false;
        }
        return true;
    }
    bool find(const char* query,bool exact,bool backwards=false){
        size_t n=length(),k=query?strlen(query):0;
        if(!k||k>n)return false;
        size_t start=backwards?(lo()?lo()-1:n):hi();
        for(size_t j=0;j<=n;j++){
            size_t p=backwards?(start+n-j)%(n+1):(start+j)%(n+1);
            if(p+k<=n&&match(draft.text+p,query,k,exact)){
                draft.anchor=p;
                draft.cursor=p+k;
                draft.mark=true;
                return true;
            }
        }
        return false;
    }
    bool replaceAll(const char* q,const char* r,bool exact,char* scratch){
        if(!q||!r||!scratch||!valid(r))return false;
        size_t k=strlen(q),v=strlen(r),n=length(),i=0,j=0;
        bool found=false;
        if(!k)return false;
        while(i<n){
            if(i+k<=n&&match(draft.text+i,q,k,exact)){
                if(v>Capacity-j)return false;
                memcpy(scratch+j,r,v);
                j+=v;
                i+=k;
                found=true;
            }
            else{
                if(j>=Capacity)return false;
                scratch[j++]=draft.text[i++];
            }
        }
        if(!found)return false;
        scratch[j]=0;
        return replace(0,n,scratch);
    }
    unsigned row(size_t p)const{
        unsigned r=0;
        for(size_t i=0;i<p&&draft.text[i];i++)if(draft.text[i]=='\n')++r;
        return r;
    }
    unsigned rows()const{
        return row(length())+1;
    }
    size_t rowStart(unsigned r)const{
        size_t p=0;
        while(r&&draft.text[p]){
            if(draft.text[p++]=='\n')--r;
        }
        return p;
    }
    unsigned column()const{
        auto p=draft.cursor;
        return EditorRC1::column(draft.text+EditorRC1::start(draft.text,p),draft.text+p);
    }
    void go(unsigned rowNo,unsigned col){
        size_t a=rowStart(rowNo),b=EditorRC1::end(draft.text,a);
        move(EditorRC1::atColumn(draft.text+a,draft.text+b,col)-draft.text);
    }
    void vertical(int dir){
        move(EditorRC1::vertical(draft.text,draft.cursor,dir));
    }
    void reveal(unsigned visible,unsigned cols){
        unsigned r=row(draft.cursor),c=column();
        if(r<top)top=r;
        else if(r>=top+visible)top=r-visible+1;
        if(c<left)left=c;
        else if(c>=left+cols)left=c-cols+1;
    }
};
