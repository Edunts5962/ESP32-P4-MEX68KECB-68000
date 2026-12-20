#pragma once
#include <stdint.h>
#include <stddef.h>
// 24-bit MC68000 address space. All search reads are confined to base RAM/ROM.
namespace MemoryExplorer52 {
    constexpr unsigned Last=0xffffffu, PageBytes=176, LastPage=0xffff50u;
    struct State {
        unsigned first=0, last=Last, width=1, columns=16;
        unsigned selected=Last+1u, snapshotLength=0;
        static constexpr unsigned Rows=9;
        unsigned pageBytes() const {
            return Rows*columns;
        }
        unsigned maxBase() const {
            return Last+1u-pageBytes();
        }
        void setColumns(unsigned n) {
            if(n==8||n==16)columns=n;
        }
        int hit(int x,int y) const {
            if(x<100||x>=628||y<134||y>=413)return -1;
            return (y-134)/31*int(columns)+(x-100)/(528/int(columns));
        }
        unsigned snapshotBase=0;
        int16_t snapshot[PageBytes]{
        };
        bool captured=false;
        unsigned match=Last+1u, patternBytes=0;
        uint8_t pattern[4]{
        };
        bool contains(unsigned a,unsigned n=1) const {
            return n && a>=first && a<=last && n-1<=last-a;
        }
        unsigned clamp(unsigned a) const {
            if(a<first)a=first;
            if(a>last)a=last;
            a&=~(columns-1u);
            return a>maxBase()?maxBase():a;
        }
        unsigned scroll(unsigned a,int rows) const {
            int64_t v=int64_t(a)+int64_t(rows)*columns;
            return clamp(v<0?0:v>Last?Last:unsigned(v));
        }
        bool range(unsigned lo,unsigned hi) {
            if(lo>hi||hi>Last)return false;
            first=lo;
            last=hi;
            match=Last+1u;
            if(!contains(selected))selected=Last+1u;
            return true;
        }
        void reveal(unsigned a) {
            if(!contains(a))range(0,Last);
        }
        void nextWidth(){
            width=width==1?2:width==2?4:1;
        }
        void setPattern(uint32_t v,unsigned n) {
            patternBytes=n<=4?n:0;
            match=Last+1u;
            if(!patternBytes)return;
            for(unsigned i=0;i<n;++i)pattern[i]=uint8_t(v>>(8*(n-1-i)));
        }
        template<class Read> unsigned search(unsigned start,Read read) const {
            // No side effects on ACIA/PIA or optional extension addresses.
            if(!patternBytes||first>0xbfffu)return Last+1u;
            unsigned stop=last<0xbfffu?last:0xbfffu;
            if(start<first)start=first;
            for(unsigned a=start;a<=stop&&patternBytes-1<=stop-a;++a){
                unsigned i=0;
                while(i<patternBytes&&read(a+i)==pattern[i])++i;
                if(i==patternBytes)return a;
            }
            return Last+1u;
        }
        template<class Read> void capture(unsigned base,Read read) {
            snapshotBase=base;
            captured=true;
            snapshotLength=pageBytes();
            for(unsigned i=0;i<snapshotLength;++i)snapshot[i]=int16_t(read(base+i));
        }
        bool changed(unsigned a,int v) const {
            return captured&&a>=snapshotBase&&a-snapshotBase<snapshotLength&&snapshot[a-snapshotBase]!=v;
        }
    };
    inline const char* region(unsigned a){
        if(a<8)return "RESET VECTORS (ROM)";
        if(a<0x8000)return "RAM";
        if(a<0xc000)return "TUTOR ROM";
        if(a>=0x10000&&a<=0x1ffff)return "I/O (READ ONLY)";
        return "UNMAPPED / OPTIONAL";
    }
}
