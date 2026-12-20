#pragma once
#include "src/NativeAsm.h"
#include <cstring>
// Snapshot independent of the draft and assembly work buffers. UI-owned PSRAM.
struct LoadedSource33 {
    uint16_t map[8192];
    uint8_t bytes[MEX_ASM_RAM];
    uint8_t mask[MEX_ASM_MASK];
    char text[8193];
    unsigned span;

    void capture(const char* source, const uint16_t* lines, const uint8_t* data,
    const uint8_t* seen, unsigned size) {
        memcpy(map, lines, sizeof map);
        memcpy(bytes, data, size);
        memcpy(mask, seen, sizeof mask);
        memcpy(text, source, strlen(source)+1);
        span = size;
    }
    bool contains(unsigned offset) const {
        return offset < span && (mask[offset >> 3] & (1u << (offset & 7)));
    }
    template<class Peek> bool intact(Peek peek) const {
        for (unsigned i=0; i<span; ++i)
        if (contains(i) && peek(MEX_ASM_BASE+i)!=bytes[i]) return false;
        return true;
    }
    template<class Peek> unsigned line(unsigned pc, unsigned length, Peek peek) const {
        if (pc<MEX_ASM_BASE || pc>=0x8000 || length<2 || length>10 || (length&1u)) return 0;
        for (unsigned j=0; j<length; ++j) {
            unsigned offset=pc-MEX_ASM_BASE+j;
            if (!contains(offset) || peek(pc+j)!=bytes[offset]) return 0;
        }
        for (unsigned i=0; i<8192; ++i) if (map[i]==pc) return i+1;
        return 0;
    }
};
