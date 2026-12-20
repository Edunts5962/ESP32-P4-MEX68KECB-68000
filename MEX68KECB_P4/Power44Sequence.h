#pragma once
#include <stdint.h>
// Nonblocking virtual power. Time comparisons remain valid across millis() wrap.
struct Power44Sequence {
    static constexpr uint32_t DelayMs=3000, VisibleMs=500;
    bool pending=false, shown=false;
    uint32_t started=0, firstFrame=0;
    void begin(uint32_t now){
        pending=true;
        shown=false;
        started=now;
        firstFrame=0;
    }
    void cancel(){
        pending=false;
        shown=false;
    }
    void presented(uint32_t now){
        if(pending&&!shown){
            shown=true;
            firstFrame=now;
        }
    }
    bool ready(uint32_t now) const {
        return pending&&shown&&uint32_t(now-started)>=DelayMs&&uint32_t(now-firstFrame)>=VisibleMs;
    }
};
