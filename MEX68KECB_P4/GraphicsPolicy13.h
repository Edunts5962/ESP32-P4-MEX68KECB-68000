#pragma once
#include <stdint.h>
namespace GraphicsPolicy13 {
    // Never select an unqualified accelerator, even in forced mode.
    constexpr bool selectPpa(bool qualified, uint32_t cpuUs, uint32_t ppaUs, bool force=false) {
        return qualified && (force || (ppaUs > 0 && ppaUs < cpuUs));
    }
}
