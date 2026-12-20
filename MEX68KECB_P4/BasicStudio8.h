#pragma once
#include <cstring>
#include <cstdio>
#include <cstdlib>
// A source buffer, not a BASIC interpreter. Only the original ROM executes BASIC.
namespace Basic8 {
    constexpr unsigned Capacity = 3600, Line = 100;
    // Source-level checks only: the historical ROM owns syntax and execution.
    struct Check {
        unsigned row;
        const char* error;
    };
    inline bool fail(Check* check, unsigned row, const char* error) {
        if (check) *check = {
            row, error
        };
        return false;
    }
    inline unsigned number(const char* p) {
        unsigned n = 0;
        while (*p >= '0' && *p <= '9') {
            n = n * 10u + unsigned(*p++ - '0');
            if (n > 32767u) return 0;
        }
        return *p == ' ' ? n : 0;
    }
    inline bool uniqueLines(const char* source, Check* check = nullptr) {
        // The source is normalized. Duplicate numbers would overwrite earlier lines in ROM.
        unsigned row = 1;
        for (const char* p = source; *p; p = strchr(p, '\n') + 1, ++row) {
            const unsigned n = number(p);
            for (const char* q = source; q < p; q = strchr(q, '\n') + 1)
            if (number(q) == n) return fail(check, row, "Duplicate line number");
        }
        return true;
    }
    inline bool insert(char* text, unsigned& cursor, char c) {
        const unsigned n = unsigned(strlen(text));
        if (cursor > n || n >= Line || c < 32 || c > 126) return false;
        memmove(text + cursor + 1, text + cursor, n - cursor + 1);
        text[cursor++] = c;
        return true;
    }
    inline bool backspace(char* text, unsigned& cursor) {
        const unsigned n = unsigned(strlen(text));
        if (!cursor || cursor > n) return false;
        memmove(text + cursor - 1, text + cursor, n - cursor + 1);
        --cursor;
        return true;
    }
    inline bool normalize(const char* in, char* out, Check* check = nullptr) {
        unsigned n=0, col=0, row=1;
        bool numbered=false;
        for (;*in;++in) {
            unsigned char c=*in;
            if(c=='\r' && in[1]=='\n') continue;
            if(c=='\r') c='\n';
            if(c=='\n') {
                if(col && !numbered) return fail(check,row,"Numbered line required");
                if(col) {
                    if(n>=Capacity-1)return fail(check,row,"Source too long");
                    out[n++]='\n';
                }
                col=0;
                numbered=false;
                ++row;
                continue;
            }
            if(c<32 || c>126) return fail(check,row,"Printable ASCII required");
            if(n>=Capacity-2) return fail(check,row,"Source too long");
            if(col>=Line) return fail(check,row,"Line too long (100 chars)");
            if(!col) numbered=c>='0'&&c<='9';
            out[n++]=char(c);
            ++col;
        }
        if(col) {
            if(!numbered)return fail(check,row,"Numbered line required");
            out[n++]='\n';
        }
        out[n]=0;
        // Reject immediate commands or malformed numbered lines. BASIC syntax remains ROM-owned.
        row = 1;
        for(const char* p=out;*p; ++row) {
            const char* end=p;
            while (*end >= '0' && *end <= '9') ++end;
            if(!number(p)) return fail(check,row,"Line number 1..32767 and space required");
            while (*end == ' ') ++end;
            if (*end == '\n' || !*end) return fail(check,row,"Statement required");
            p=strchr(p,'\n')+1;
        }
        return true;
    }
    struct Draft {
        char text[Capacity]{
        };
        unsigned revision=0;
        bool assign(const char* s, Check* check = nullptr) {
            char temp[Capacity];
            if(!normalize(s,temp,check))return false;
            strcpy(text,temp);
            ++revision;
            return true;
        }
        // A work-in-progress may be syntactically incomplete. Only explicit verification,
        // save or transfer uses the historical normalized representation.
        bool assignEditable(const char* s) {
            if(!s || strlen(s)>=Capacity) return false;
            for(const unsigned char* p=(const unsigned char*)s; *p; ++p)
            if(*p!='\n' && (*p<32 || *p>126)) return false;
            if(strcmp(text,s)) {
                strcpy(text,s);
                ++revision;
            }
            return true;
        }
        unsigned lines() const {
            unsigned n=0;
            for(const char* p=text;*p;++p)if(*p=='\n')++n;
            size_t len=strlen(text);
            return n+(len&&text[len-1]!='\n');
        }
        bool get(unsigned row,char* dst) const {
            const char* p=text;
            while(row--&&*p){
                const char* z=strchr(p,'\n');
                p=z?z+1:p+strlen(p);
            }
            if(!*p){
                dst[0]=0;
                return false;
            }
            const char* z=strchr(p,'\n');
            size_t n=z?size_t(z-p):strlen(p);
            if(n>Line){
                dst[0]=0;
                return false;
            }
            memcpy(dst,p,n);
            dst[n]=0;
            return true;
        }
        bool edit(unsigned row,const char* s) {
            if(row>lines()||strlen(s)>Line||strchr(s,'\r')||strchr(s,'\n'))return false;
            char temp[Capacity];
            const char* p=text;
            unsigned i=0;
            while(i++<row&&*p){
                const char* z=strchr(p,'\n');
                p=z?z+1:p+strlen(p);
            }
            size_t head=p-text;
            const char* z=strchr(p,'\n');
            const char* tail=z?z+1:p+strlen(p);
            size_t n=strlen(s);
            if(head+n+(n?1:0)+strlen(tail)>=Capacity)return false;
            memcpy(temp,text,head);
            size_t pos=head;
            if(n){
                memcpy(temp+pos,s,n);
                pos+=n;
                temp[pos++]='\n';
            }
            strcpy(temp+pos,tail);
            return assign(temp);
        }
    };
    struct Example {
        const char* name;
        const char* source;
    };
    static constexpr Example examples[]={
        {
            "Carres / Squares","10 FOR I=1 TO 5\n20 PRINT I*I\n30 NEXT I\n"
        },
        {
            "Somme / Sum","10 S=0\n20 FOR I=1 TO 100\n30 S=S+I\n40 NEXT I\n50 PRINT S\n"
        },
        {
            "Calcul / Arithmetic","10 A=7\n20 B=3\n30 PRINT A+B\n40 PRINT A*B\n"
        },
        {
            "Compteur / Counter","10 FOR I=1 TO 10\n20 PRINT I\n30 NEXT I\n"
        },
        {
            "Perimetre / Perimeter","10 A=6\n20 B=4\n30 PRINT 2*(A+B)\n"
        },
        {
            "Table / Times table","10 FOR I=1 TO 5\n20 PRINT I*7\n30 NEXT I\n"
        }
    };
    constexpr unsigned ExampleCount = sizeof examples / sizeof examples[0];
}
