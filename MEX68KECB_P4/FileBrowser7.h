#pragma once
#include <cstring>
#include <cstdio>
#include <strings.h>
#include <stdint.h>
// Safe SD path handling. No drive prefixes, traversal or silent truncation.
namespace FileBrowser7 {
    constexpr unsigned PathSize = 480, PageSize = 6;
    enum Kind {
        Other, Asm, Basic, S19, Text, Wav, Bin };
    inline bool component(const char* name) {
        if (!name || !*name || !strcmp(name,".") || !strcmp(name,"..") || strlen(name)>255) return false;
        for (const unsigned char* p=(const unsigned char*)name; *p; ++p)
        if (*p<32 || *p==127 || *p=='/' || *p=='\\' || *p==':' || *p=='*' || *p=='?' || *p=='"' || *p=='<' || *p=='>' || *p=='|') return false;
        return true;
    }
    inline bool join(const char* folder,const char* name,char* out,unsigned cap) {
        if (!folder || folder[0]!='/' || !component(name) || !out || !cap) return false;
        const size_t n=strlen(folder), m=strlen(name), sep=n>1;
        if (n+sep+m>=cap) return false;
        memcpy(out,folder,n);
        if(sep)out[n]='/';
        memcpy(out+n+sep,name,m+1);
        return true;
    }
    inline bool parent(char* path) {
        if (!path || path[0]!='/' || !path[1]) return false;
        char* slash=strrchr(path,'/');
        if(slash==path)path[1]=0;
        else *slash=0;
        return true;
    }
    inline Kind kind(const char* name) {
        const char* ext=name?strrchr(name,'.'):nullptr;
        if(!ext)return Other;
        if(!strcasecmp(ext,".asm"))return Asm;
        if(!strcasecmp(ext,".bas"))return Basic;
        if(!strcasecmp(ext,".s19")||!strcasecmp(ext,".srec")||!strcasecmp(ext,".s28")||!strcasecmp(ext,".s37"))return S19;
        if(!strcasecmp(ext,".bin"))return Bin;
        if(!strcasecmp(ext,".wav"))return Wav;
        if(!strcasecmp(ext,".txt"))return Text;
        return Other;
    }
    inline bool printable(const char* data,size_t n) {
        for(size_t i=0;i<n;++i){
            unsigned char c=data[i];
            if(c!=9&&c!=10&&c!=13&&(c<32||c>126))return false;
        }
        return true;
    }
}
