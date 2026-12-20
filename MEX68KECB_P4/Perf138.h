#pragma once
#include <stdint.h>
#include "ResourceDiag43.h"
// Single owner (Arduino loop). No allocation or extra peripheral access.
namespace Perf138 {
#ifndef MEX_DIAG_REFRESH_MS
#define MEX_DIAG_REFRESH_MS 1000u
#endif
    static_assert(MEX_DIAG_REFRESH_MS >= 250u && MEX_DIAG_REFRESH_MS <= 1000u,
    "Diagnostic refresh must remain between 250 and 1000 ms");
    constexpr bool diagDue(uint32_t now, uint32_t last) {
        return uint32_t(now - last) >= MEX_DIAG_REFRESH_MS;
    }
    struct Stats {
        ResourceDiag43::Timing period, touch, audio, serialTx, serialRx, fileList, search, state;
        uint32_t previousStart = 0;
        uint32_t periodsOver100ms = 0;
        bool started = false;
        void beginLoop(uint32_t now) {
            if (started) {
                const uint32_t elapsed = now - previousStart;
                period.add(elapsed);
                if (elapsed >= 100000u && periodsOver100ms != UINT32_MAX) ++periodsOver100ms;
            }
            previousStart = now;
            started = true;
        }
    };
    // Inclusive elapsed time; nested operations must not be summed.
    struct Scope {
        ResourceDiag43::Timing& timing;
        uint32_t (*clock)();
        const uint32_t start;
        Scope(ResourceDiag43::Timing& t, uint32_t (*fn)()) : timing(t), clock(fn), start(fn()) {
        }
        ~Scope() {
            timing.add(clock() - start);
        }
        Scope(const Scope&) = delete;
        Scope& operator=(const Scope&) = delete;
    };
}
