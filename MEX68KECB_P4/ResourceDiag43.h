#pragma once
#include <stdint.h>
// Single-owner loop instrumentation. No allocation, no ISR logging.
namespace ResourceDiag43 {
    struct Timing {
        uint32_t count=0, last=0, peak=0;
        void add(uint32_t us) {
            ++count;
            last=us;
            if (us>peak) peak=us;
        }
    };
    struct Stats {
        Timing draw, rotation, transfer, cpu, web, flash, loop;
        uint32_t sent=0, skipped=0, failed=0, flashFailed=0, transitions=0;
        void frame(bool shown, bool ready, uint32_t rot, uint32_t tx) {
            if (shown) {
                ++sent;
                rotation.add(rot);
                transfer.add(tx);
            }
            else if (ready) ++skipped;
            else ++failed;
        }
    };
    constexpr bool deduplicate(bool powered, bool calibrating, bool pending,
    bool closingPower, bool menuAnimating) {
        return powered && !calibrating && !pending && !closingPower && !menuAnimating;
    }
    constexpr bool allowAutosave(uint32_t now, uint32_t lastView, bool animating) {
        return !animating && uint32_t(now-lastView)>=750u;
    }
}
