#pragma once
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <strings.h>
#include "FileBrowser7.h"
// a modern, persistent virtual C60. Its data-tone simulation is NOT the
// electrical Motorola PORT 4 protocol. All positions are simulated milliseconds.
namespace Cassette46 {
    constexpr unsigned Count = 8, Rows = 5, Limit = 512;
    constexpr uint32_t FaceMs = 30u * 60u * 1000u;
    constexpr unsigned Baud = 300, LeaderMs = 1600, TailMs = 400, GapMs = 1000;
    constexpr size_t MaxPayload = 100u * 1024u, MaxRecord = MaxPayload + 256;
    constexpr const char* Root = "/MEX68K/tapes";
    constexpr const char* Prefix = "/MEX68K/tapes/";
    enum class Type : char {
        Basic='B', Asm='A', Machine='S' };
    inline bool validType(char c) {
        return c=='B'||c=='A'||c=='S';
    }
    inline uint32_t duration(size_t n) {
        if (!n || n>MaxPayload) return 0;
        return LeaderMs + uint32_t((uint64_t(n)*10000+Baud-1)/Baud) + TailMs;
    }
    inline bool wordChar(char c) {
        return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-';
    }
    inline int digit(char c,unsigned base) {
        int v=c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:c>='a'&&c<='f'?c-'a'+10:-1;
        return v>=0&&unsigned(v)<base?v:-1;
    }
    inline bool number(const char* p,unsigned n,unsigned base,uint32_t& v) {
        v=0;
        for(unsigned i=0;i<n;++i){
            int d=digit(p[i],base);
            if(d<0)return false;
            v=v*base+unsigned(d);
        }
        return true;
    }
    struct Record {
        unsigned cassette=0, face=0, ordinal=0;
        uint32_t start=0, length=0;
        Type type=Type::Basic;
        char title[81]{
        };
        char leaf[112]{
        };
        uint64_t bytes=0;
        bool legacy=false, pending=false;
    };
    inline bool parseLeaf(const char* s,Record& out,bool allowPending=false) {
        out={
        };
        if(!s)return false;
        size_t n=strlen(s);
        bool pending=false;
        constexpr const char* a=".MEX27-PENDING";
        constexpr const char* b=".MEX28-PENDING";
        const size_t suffix=strlen(a);
        if(n>suffix&&(!strcasecmp(s+n-suffix,a)||!strcasecmp(s+n-suffix,b))) {
            if(!allowPending)return false;
            n-=suffix;
            pending=true;
        }
        if(n<34||n>=sizeof out.leaf||strncasecmp(s,"K46C",4)||s[11]!='_'||s[19]!='_'||s[27]!='_'||s[29]!='_'||strncasecmp(s+n-3,".K7",3))return false;
        uint32_t c=0,o=0,start=0,dur=0;
        if(!number(s+4,2,10,c)||!number(s+7,4,10,o)||!number(s+12,7,16,start)||!number(s+20,7,16,dur)||!c||c>Count||!o||!dur||start>=FaceMs||dur>FaceMs-start)return false;
        const unsigned f=s[6]=='A'||s[6]=='a'?1:s[6]=='B'||s[6]=='b'?2:0;
        if(!f||!validType(s[28])||n-33>=sizeof out.title)return false;
        for(size_t i=30;i<n-3;++i)if(!wordChar(s[i]))return false;
        out.cassette=c;
        out.face=f;
        out.ordinal=o;
        out.start=start;
        out.length=dur;
        out.type=Type(s[28]);
        out.pending=pending;
        memcpy(out.title,s+30,n-33);
        memcpy(out.leaf,s,n);
        return true;
    }
    inline bool pathAllowed(const char* path) {
        Record r;
        return path&&!strncmp(path,Prefix,strlen(Prefix))&&parseLeaf(path+strlen(Prefix),r);
    }
    inline bool parseLabel(const char* leaf,unsigned& cassette,unsigned& revision) {
        uint32_t c=0,r=0;
        if(!leaf||strlen(leaf)!=15||strncasecmp(leaf,"K46L",4)||leaf[6]!='_'||strncasecmp(leaf+11,".TXT",4)||!number(leaf+4,2,10,c)||!number(leaf+7,4,10,r)||!c||c>Count||!r)return false;
        cassette=c;
        revision=r;
        return true;
    }
    inline bool labelAllowed(const char* path) {
        unsigned c=0,r=0;
        return path&&!strncmp(path,Prefix,strlen(Prefix))&&parseLabel(path+strlen(Prefix),c,r);
    }
    // append-only virtual cassette write protection; no physical SD lock.
    inline bool parseProtection(const char* leaf,unsigned& cassette,unsigned& revision) {
        if(!leaf||strlen(leaf)!=15||strncasecmp(leaf,"K46P",4))return false;
        char normalized[16];
        memcpy(normalized,leaf,16);
        normalized[3]='L';
        return parseLabel(normalized,cassette,revision);
    }
    inline bool protectionAllowed(const char* path) {
        unsigned c=0,r=0;
        return path&&!strncmp(path,Prefix,strlen(Prefix))&&parseProtection(path+strlen(Prefix),c,r);
    }
    inline bool validProtection(const char* data,size_t n) {
        return data&&((n==4&&!memcmp(data,"LOCK",4))||(n==6&&!memcmp(data,"UNLOCK",6)));
    }
    inline bool validLabel(const char* s,size_t n) {
        if(!s||!n||n>32)return false;
        for(size_t i=0;i<n;++i)if(!wordChar(s[i])&&s[i]!=' ')return false;
        return s[0]!=' '&&s[n-1]!=' ';
    }
    inline bool makeLeaf(char* dst,size_t cap,unsigned cassette,unsigned face,unsigned ordinal,uint32_t start,uint32_t len,Type type,const char* name) {
        char stem[51]{
        };
        unsigned i=0;
        if(!name)return false;
        for(;*name&&*name!='.'&&i<sizeof stem-1;++name)stem[i++]=wordChar(*name)?*name:'_';
        if(!i)strcpy(stem,"PROGRAM");
        int n=snprintf(dst,cap,"K46C%02u%c%04u_%07lX_%07lX_%c_%s.K7",cassette,face==1?'A':'B',ordinal,(unsigned long)start,(unsigned long)len,char(type),stem);
        Record r;
        return face>=1&&face<=2&&n>0&&size_t(n)<cap&&parseLeaf(dst,r);
    }
    inline uint32_t crc32(const char* p,size_t n) {
        uint32_t v=0xffffffffu;
        for(size_t i=0;i<n;++i){
            v^=uint8_t(p[i]);
            for(unsigned k=0;k<8;++k)v=(v>>1)^((0u-(v&1u))&0xedb88320u);
        }
        return ~v;
    }
    inline bool validName(const char* name) {
        return name&&strlen(name)<80&&FileBrowser7::component(name)&&FileBrowser7::printable(name,strlen(name))&&!strchr(name,'\t');
    }
    struct Payload {
        Type type=Type::Basic;
        unsigned profile=0;
        char name[80]{
        };
        const char* text=nullptr;
        size_t size=0;
    };
    inline size_t pack(char* out,size_t cap,Type type,unsigned profile,const char* name,const char* payload,size_t n) {
        if(!out||!validName(name)||!validType(char(type))||profile>3||!n||n>MaxPayload||!payload||!FileBrowser7::printable(payload,n))return 0;
        int h=snprintf(out,cap,"MEXK7/1\n%c %u %lu %08lX\n%s\n",char(type),profile,(unsigned long)n,(unsigned long)crc32(payload,n),name);
        if(h<=0||size_t(h)>=cap||n>=cap-size_t(h))return 0;
        memcpy(out+h,payload,n);
        out[h+n]=0;
        return size_t(h)+n;
    }
    inline bool unpack(const char* in,size_t n,Payload& out) {
        out={
        };
        if(!in||n<25||n>MaxRecord||memcmp(in,"MEXK7/1\n",8)||memchr(in,0,n)||!FileBrowser7::printable(in,n))return false;
        const char* end=in+n;
        const char* meta=in+8;
        const char* nl=(const char*)memchr(meta,'\n',size_t(end-meta));
        if(!nl||nl-meta>=64)return false;
        char header[64]{
        };
        memcpy(header,meta,size_t(nl-meta));
        char t=0;
        unsigned profile=0;
        unsigned long bytes=0,crc=0;
        int consumed=0;
        if(sscanf(header,"%c %u %lu %8lx%n",&t,&profile,&bytes,&crc,&consumed)!=4||consumed!=nl-meta||!validType(t)||profile>3||!bytes||bytes>MaxPayload||crc>UINT32_MAX)return false;
        const char* name=nl+1;
        nl=(const char*)memchr(name,'\n',size_t(end-name));
        if(!nl||nl==name||nl-name>=int(sizeof out.name))return false;
        memcpy(out.name,name,size_t(nl-name));
        const char* data=nl+1;
        if(!validName(out.name)||size_t(end-data)!=bytes||crc32(data,bytes)!=uint32_t(crc))return false;
        out.type=Type(t);
        out.profile=profile;
        out.size=bytes;
        out.text=data;
        return true;
    }
    // Generated data-tone signal: 300 baud, 8N1, mark 2400 Hz, space 1200 Hz.
    // This profile is an explicitly modern simulation, not Motorola PORT 4.
    constexpr uint32_t AudioRate=48000, BitFrames=AudioRate/Baud;
    inline bool markAt(const char* data,size_t n,uint32_t frame) {
        if(frame<LeaderMs*48u)return true;
        uint32_t bit=(frame-LeaderMs*48u)/BitFrames;
        if(bit>=n*10u)return true;
        unsigned at=bit%10u;
        return at==0?false:at==9?true:((uint8_t(data[bit/10u])>>(at-1))&1u)!=0;
    }
    inline int16_t sample(const char* data,size_t n,uint32_t frame) {
        // 40 samples per 1200-Hz period, 20 per 2400-Hz period; exact phase
        // continuity at the 160-sample bit boundaries. Small fixed sine table.
        constexpr int16_t wave[40]={
            0,1251,2472,3632,4702,5657,6472,7128,7608,7902,8000,7902,7608,7128,6472,5657,4702,3632,2472,1251,0,-1251,-2472,-3632,-4702,-5657,-6472,-7128,-7608,-7902,-8000,-7902,-7608,-7128,-6472,-5657,-4702,-3632,-2472,-1251
        };
        if(frame>=uint64_t(duration(n))*48u)return 0;
        return wave[(frame*(markAt(data,n,frame)?2u:1u))%40u];
    }
    // S1/S9 encoding of a contiguous, caller-validated RAM image.
    inline bool srec(char* out,size_t cap,size_t& pos,char type,uint16_t address,const uint8_t* data,unsigned n) {
        if(n>32||pos>=cap||cap-pos<13u+2u*n)return false;
        unsigned sum=n+3+(address>>8)+(address&255);
        int h=snprintf(out+pos,cap-pos,"S%c%02X%04X",type,n+3,unsigned(address));
        if(h!=8)return false;
        pos+=8;
        const char* hex="0123456789ABCDEF";
        for(unsigned i=0;i<n;++i){
            sum+=data[i];
            out[pos++]=hex[data[i]>>4];
            out[pos++]=hex[data[i]&15];
        }
        unsigned check=(~sum)&255;
        out[pos++]=hex[check>>4];
        out[pos++]=hex[check&15];
        out[pos++]='\n';
        out[pos]=0;
        return true;
    }
    enum class Motion : uint8_t {
        Stop, Play, Rec, Rew, Forward, Pause };
    struct Transport {
        Motion motion=Motion::Stop, resume=Motion::Stop;
        uint32_t from=0,to=0,pos=0,started=0,elapsed=0;
        unsigned speed=1;
        bool active()const{
            return motion!=Motion::Stop;
        }
        bool moving()const{
            return active()&&motion!=Motion::Pause;
        }
        void begin(Motion m,uint32_t a,uint32_t b,uint32_t now,unsigned s){
            motion=m;
            resume=m;
            from=pos=a;
            to=b;
            started=now;
            elapsed=0;
            speed=s?s:1;
        }
        bool tick(uint32_t now) {
            if(!moving())return false;
            uint32_t distance=from>to?from-to:to-from;
            uint64_t moved=uint64_t(uint32_t(now-started))*speed;
            uint32_t delta=moved>=distance?distance:uint32_t(moved);
            elapsed=delta;
            pos=from>to?from-delta:from+delta;
            return delta==distance;
        }
        void stop(){
            motion=resume=Motion::Stop;
        }
    };
}
