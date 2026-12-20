#pragma once
#include <stdint.h>
#include <string.h>
#include "src/TerminalScreen.h"
namespace HomeCrt21 {
template<unsigned Columns, unsigned Rows> struct Visible {
    char lines[Rows][Columns+1]{};
    unsigned count=0;
    void append(const char* text, unsigned n) {
        char* dest=lines[count%Rows];
        memcpy(dest,text,n); dest[n]=0; ++count;
    }
    void capture(const TerminalScreen& terminal) {
        count=0;
        for(uint32_t i=terminal.first();; ++i) {
            const char* text=terminal.line(i);
            unsigned len=unsigned(strlen(text));
            if(!len) append(text,0);
            for(unsigned offset=0;offset<len;offset+=Columns) {
                unsigned remaining=len-offset;
                append(text+offset,remaining<Columns?remaining:Columns);
            }
            if(i==terminal.last()) break;
        }
    }
    unsigned size() const { return count<Rows?count:Rows; }
    const char* line(unsigned i) const {
        return i<size()?lines[(count-size()+i)%Rows]:"";
    }
};
}
