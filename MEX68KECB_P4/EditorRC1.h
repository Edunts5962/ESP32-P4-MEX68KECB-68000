#pragma once
#include <stddef.h>
#include <string.h>
namespace EditorRC1 {
    inline unsigned advance(char c,unsigned col){
        return c=='\t'?4-col%4:1;
    }
    inline unsigned column(const char* begin,const char* end){
        unsigned c=0;
        for(;begin<end;++begin)c+=advance(*begin,c);
        return c;
    }
    inline const char* atColumn(const char* begin,const char* end,unsigned target){
        unsigned c=0;
        while(begin<end){
            unsigned n=advance(*begin,c);
            if(target<c+(n+1)/2)break;
            c+=n;
            ++begin;
        }
        return begin;
    }
    inline size_t start(const char* text,size_t pos){
        while(pos&&text[pos-1]!='\n')--pos;
        return pos;
    }
    inline size_t end(const char* text,size_t pos){
        while(text[pos]&&text[pos]!='\n')++pos;
        return pos;
    }
    inline size_t vertical(const char* t,size_t pos,int dir){
        size_t a=start(t,pos),b=end(t,pos);
        unsigned col=column(t+a,t+pos);
        if(dir<0){
            if(!a)return pos;
            b=a-1;
            a=start(t,b);
        }
        else{
            if(!t[b])return pos;
            a=b+1;
            b=end(t,a);
        }
        return atColumn(t+a,t+b,col)-t;
    }
    inline bool erase(char* text,size_t pos){
        if(!text[pos])return false;
        memmove(text+pos,text+pos+1,strlen(text+pos));
        return true;
    }
    inline void objectBytes(const unsigned char* bytes,unsigned n,char* out,size_t cap){
        const char* h="0123456789ABCDEF";
        size_t j=0;
        if(!cap)return;
        for(unsigned i=0;i<n&&j+3<cap;i++){
            if(i)out[j++]=' ';
            out[j++]=h[bytes[i]>>4];
            out[j++]=h[bytes[i]&15];
        }
        out[j]=0;
    }
}
