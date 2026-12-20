#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cstdio>
namespace Capture59 {
constexpr char Root[] = "/MEX68K/CAPTURES";
constexpr size_t MaxJpeg = 1536000;
constexpr unsigned MaxSession=9999, MaxImage=9999;
inline bool digits(const char* p, unsigned n) {
    unsigned value=0;
    for(unsigned i=0;i<n;++i){if(p[i]<'0'||p[i]>'9')return false;value=value*10+unsigned(p[i]-'0');}
    return value!=0;
}
inline bool session(const char* name) {
    return name && ((strlen(name)==12 && !strncmp(name,"SESSION_",8) && digits(name+8,4)) ||
                    (strlen(name)==5 && name[0]=='S' && digits(name+1,4)));
}
inline bool leaf(const char* name) {
    if(!name)return false;
    size_t n=strlen(name);
    if(n<10||n>40||!digits(name,4)||name[4]!='_'||(strcmp(name+n-4,".jpg")&&strcmp(name+n-4,".JPG")))return false;
    for(size_t i=5;i<n-4;++i)if(!((name[i]>='A'&&name[i]<='Z')||(name[i]>='0'&&name[i]<='9')||name[i]=='_'))return false;
    return true;
}
inline bool directory(const char* path){return path&&!strncmp(path,"/MEX68K/CAPTURES/",17)&&session(path+17);}
inline bool path(const char* p){
    if(!p||strncmp(p,"/MEX68K/CAPTURES/",17))return false;
    const char* slash=strchr(p+17,'/');
    if(!slash)return false;
    const size_t n=size_t(slash-(p+17));
    if(n!=5&&n!=12)return false;
    char s[13]={};memcpy(s,p+17,n);
    return session(s)&&leaf(slash+1);
}
inline const char* shortView(const char* name){
    if(!strncmp(name,"DEBUG",5))return "DBG";
    if(!strncmp(name,"SETTINGS",8))return "SET";
    if(!strncmp(name,"FILES",5))return "FIL";
    if(!strncmp(name,"BASIC",5))return "BAS";
    if(!strncmp(name,"HOME",4))return "HOM";
    if(!strncmp(name,"TERM",4))return "TUT";
    if(!strncmp(name,"ASM",3))return "ASM";
    if(!strncmp(name,"MEM",3))return "MEM";
    if(!strncmp(name,"POWER",5))return "PWR";
    if(!strncmp(name,"TAPE",4))return "TAP";
    if(!strncmp(name,"LEARN",5))return "ACA";
    if(!strncmp(name,"KNOWLEDGE",9))return "ATL";
    if(!strncmp(name,"DIAG",4))return "DIA";
    if(!strncmp(name,"PROCESS",7))return "PRC";
    return "SCR";
}
inline bool imagePath(char* out,size_t cap,const char* dir,unsigned index,const char* view){
    if(!out||!cap||!session(dir)||!index||index>MaxImage||!view)return false;
    const bool shortName=strlen(dir)==5;
    const int n=snprintf(out,cap,"%s/%s/%04u_%s.%s",Root,dir,index,shortName?shortView(view):view,shortName?"JPG":"jpg");
    return n>0&&size_t(n)<cap&&path(out);
}
inline bool jpeg(const uint8_t* p,size_t n){return p&&n>=4&&n<=MaxJpeg&&p[0]==255&&p[1]==216&&p[n-2]==255&&p[n-1]==217;}
}
