#pragma once
#include <stdint.h>
// keep synchronous FFat writes away from the active debugger.
// TUTOR running at its prompt is not a loaded user program.
namespace FlashPolicy51 {
    enum class Block : uint8_t {
        None, Debug, UserRun, Busy, View, Settling };
    constexpr Block automatic(uint32_t now, uint32_t lastView, bool debug,
    bool userRunning, bool busy, bool safeView) {
        return debug ? Block::Debug : userRunning ? Block::UserRun :
        busy ? Block::Busy : !safeView ? Block::View :
        uint32_t(now - lastView) < 3000u ? Block::Settling : Block::None;
    }
    constexpr bool explicitWrite(bool debug, bool userRunning, bool shutdown) {
        return !shutdown && !debug && !userRunning;
    }
    inline const char* reason(Block b) {
        switch (b) {
            case Block::Debug: return "DEBUG";
            case Block::UserRun: return "USER_RUN";
            case Block::Busy: return "BUSY";
            case Block::View: return "VIEW";
            case Block::Settling: return "SETTLING";
            default: return "NONE";
        }
    }
}
