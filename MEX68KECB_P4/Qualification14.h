#pragma once
#include <stdint.h>
#include "ResourceDiag43.h"
// Observation only: all mutations and reads under the existing Machine mutex.
// Unsigned subtraction handles one wrap of the microsecond clock.
namespace Qualification14 {
    struct Stats {
        ResourceDiag43::Timing uiWait, workerWait, workerPeriod;
        uint32_t previousWorker = 0;
        uint32_t affinityErrors = 0, runErrors = 0;
        bool workerSeen = false;
        void worker(uint32_t before, uint32_t acquired, int actual, int target) {
            workerWait.add(acquired - before);
            if (workerSeen) workerPeriod.add(acquired - previousWorker);
            previousWorker = acquired;
            workerSeen = true;
            if (actual != target && affinityErrors != UINT32_MAX) ++affinityErrors;
        }
        void runError() {
            if (runErrors != UINT32_MAX) ++runErrors;
        }
        const char* affinity(bool dual) const {
            if (!dual) return "SINGLE";
            if (affinityErrors) return "MISMATCH";
            return workerSeen ? "OBSERVED" : "PENDING";
        }
    };
}
