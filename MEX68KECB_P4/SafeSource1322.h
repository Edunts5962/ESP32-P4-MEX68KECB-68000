#pragma once
#include "FileBrowser7.h"
namespace SafeSource1322 {
    constexpr size_t MaxBytes=8192;
    inline bool letterDigit(char c) {
        return (c>='A'&&c<='Z')||(c>='a'&&c<='z')||(c>='0'&&c<='9');
    }
    inline const char* root(bool basic) {
        return basic?"/MEX68K/basic/":"/MEX68K/asm/";
    }
    inline bool destination(bool basic,const char* name,char* out,size_t cap) {
        if(!name||!out||!cap||!FileBrowser7::component(name)||strlen(name)>48) return false;
        const char* dot=strchr(name,'.');
        if(!dot||dot==name||FileBrowser7::kind(name)!=(basic?FileBrowser7::Basic:FileBrowser7::Asm)) return false;
        for(const char* p=name;p<dot;++p) if(!letterDigit(*p)&&*p!='_'&&*p!='-') return false;
        if(strcasecmp(dot,basic?".bas":".asm")) return false;
        int n=snprintf(out,cap,"%s%s",root(basic),name);
        return n>=0&&size_t(n)<cap;
    }
    inline bool source(const char* path,bool basic) {
        if(!path||strlen(path)>=FileBrowser7::PathSize) return false;
        const char* base=root(basic);
        const size_t n=strlen(base);
        if(strncmp(path,base,n)) return false;
        const char* p=path+n;
        while(*p) {
            const char* slash=strchr(p,'/');
            const size_t len=slash?size_t(slash-p):strlen(p);
            if(!len||len>255||p[len-1]=='.'||p[len-1]==' '||p[0]==' ') return false;
            char component[256];
            memcpy(component,p,len);
            component[len]=0;
            if(!FileBrowser7::component(component)) return false;
            if(!slash) return FileBrowser7::kind(component)==(basic?FileBrowser7::Basic:FileBrowser7::Asm);
            p=slash+1;
        }
        return false;
    }
}
