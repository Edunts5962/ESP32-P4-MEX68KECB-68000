#pragma once
#include <stdint.h>
#include <stddef.h>
// Derived from Southern Cross DebugLayout39; widened to 32-bit MC68000.
namespace StudioRC3 {
    struct Cell {
        int x,y,w,h;
        constexpr bool hit(int px,int py)const{
            return px>=x&&px<x+w&&py>=y&&py<y+h;
        }
    };
    inline constexpr int SummaryCodeRight=245, SummaryCodeY=145, SummaryCodePitch=34, SummaryCodeRows=5;
    inline constexpr int SummaryCodeEnd=SummaryCodeY+SummaryCodePitch*SummaryCodeRows;
    inline constexpr int SummaryDumpY=348, SummaryDumpPitch=19, SummaryDumpEnd=SummaryDumpY+4*SummaryDumpPitch;
    inline constexpr Cell reg(unsigned id){
        return id<16?Cell{
            250+int(id/4)*134,164+int(id%4)*32,132,30
        }
        :(id<18?Cell{340+int(id-16)*224,49,220,25}:Cell{14+int(id-18)*192,425,188,18});
    }
    inline int hitReg(int x,int y){
        for(unsigned i=0;i<20;i++)if(reg(i).hit(x,y))return int(i);
        return -1;
    }
    inline constexpr Cell flag(unsigned id){
        return {
            250+int(id)*50,292,47,27
        };
    }
    inline constexpr Cell debugByte(unsigned row,unsigned col){
        return {
            83+int(col)*34,SummaryDumpY+int(row)*SummaryDumpPitch,34,SummaryDumpPitch
        };
    }
    inline constexpr Cell memByte(unsigned row,unsigned col){
        return {
            95+int(col)*33,99+int(row)*25,33,25
        };
    }
    inline int hitByte(int x,int y,bool debug){
        unsigned rows=debug?4:11;
        for(unsigned r=0;r<rows;r++)for(unsigned c=0;c<16;c++)if((debug?debugByte(r,c):memByte(r,c)).hit(x,y))return int(r*16+c);
        return -1;
    }
    inline bool parseHex(const char* s,unsigned digits,uint32_t& v){
        if(!s||!*s||!digits||digits>8)return false;
        v=0;
        unsigned n=0;
        while(*s){
            char c=*s++;
            if(++n>digits)return false;
            unsigned d=c>='0'&&c<='9'?unsigned(c-'0'):c>='A'&&c<='F'?unsigned(c-'A'+10):c>='a'&&c<='f'?unsigned(c-'a'+10):16;
            if(d>15)return false;
            v=(v<<4)|d;
        }
        return true;
    }
    inline unsigned scrollAddress(unsigned base,int rows,unsigned max){
        int64_t n=int64_t(base)+int64_t(rows)*16;
        if(n<0)return 0;
        if(n>max)return max;
        return unsigned(n);
    }
}
