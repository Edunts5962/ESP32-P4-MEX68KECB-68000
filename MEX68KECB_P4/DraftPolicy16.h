#pragma once
#include <stdint.h>
namespace DraftPolicy16 {
    constexpr uint32_t QuietMs=12000, MinWriteMs=15000, MaxPendingMs=60000;
    // Maximum pending age does not bypass CPU/graphics/dialogue safety gates.
    constexpr bool due(uint32_t now,uint32_t activity,uint32_t pendingSince,uint32_t attempt,uint32_t lastWrite) {
        return uint32_t(now-attempt)>=MinWriteMs && uint32_t(now-lastWrite)>=MinWriteMs &&
        (uint32_t(now-activity)>=QuietMs || uint32_t(now-pendingSince)>=MaxPendingMs);
    }
}
