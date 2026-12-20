#pragma once
#include <stddef.h>
#include <stdint.h>
#include <cstring>
namespace FrameCache31 {
    // No hashes: a one-pixel difference must always trigger a transfer.
    inline bool identical(const uint16_t* cached,bool valid,const uint16_t* next,size_t bytes,bool enabled){
        return enabled&&valid&&cached&&next&&memcmp(cached,next,bytes)==0;
    }
    inline bool remember(uint16_t* cached,const uint16_t* next,size_t bytes,bool enabled){
        if(!enabled||!cached||!next)return false;
        memcpy(cached,next,bytes);
        return true;
    }
}
