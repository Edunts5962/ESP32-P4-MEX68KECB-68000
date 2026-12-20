#pragma once
#include "BasicStudio8.h"
namespace BasicList32 {
    inline bool prompt(const char* line) {
        while (*line==' ') ++line;
        if (*line++!='>') return false;
        while (*line==' ') ++line;
        return !*line;
    }
    inline const char* statement(const char* line) {
        while (*line==' ') ++line;
        while (*line>='0'&&*line<='9') ++line;
        while (*line==' ') ++line;
        return line;
    }
    // Do not normalize the BASIC statement itself (quotes, spacing, case).
    inline bool equalStatement(const char* a,const char* b) {
        size_t an=strlen(a),bn=strlen(b);
        while(an&&a[an-1]==' ') --an;
        while(bn&&b[bn-1]==' ') --bn;
        return an==bn&&!memcmp(a,b,an);
    }
    struct Listing {
        unsigned seenCount=0, expectedCount=0;
        unsigned lastNumber=0;
        bool failed=false;
        void begin(const char* source) {
            seenCount=lastNumber=expectedCount=0;
            failed=false;
            for(const char* p=source;*p;++p)if(*p=='\n')++expectedCount;
        }
        void line(const char* raw,const char* source) {
            while(*raw==' ')++raw;
            if(!*raw||!strcmp(raw,"OK")||!strcmp(raw,"LIST")||!strcmp(raw,">LIST")||!strcmp(raw,"> LIST"))return;
            const unsigned n=Basic8::number(raw);
            if(!n||n<=lastNumber){
                failed=true;
                return;
            }
            char expected[Basic8::Line+1];
            for(const char* p=source;*p;){
                const char* end=strchr(p,'\n');
                if(!end||size_t(end-p)>Basic8::Line){
                    failed=true;
                    return;
                }
                if(Basic8::number(p)==n){
                    memcpy(expected,p,size_t(end-p));
                    expected[end-p]=0;
                    if(!equalStatement(statement(raw),statement(expected)))failed=true;
                    lastNumber=n;
                    ++seenCount;
                    return;
                }
                p=end+1;
            }
            failed=true;
        }
        bool verified()const{
            return !failed&&expectedCount>0&&seenCount==expectedCount;
        }
    };
}
