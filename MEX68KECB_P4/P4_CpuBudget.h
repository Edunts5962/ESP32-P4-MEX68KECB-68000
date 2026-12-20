#pragma once
#include <stdint.h>
// Four emulated CPU cycles per microsecond (4 MHz target).
// Cap elapsed time before multiplying, so long pauses cannot overflow.
// Typed arithmetic and comparisons avoid std::min/max deduction conflicts
// when the ESP32-P4 toolchain defines uint32_t as unsigned long.
constexpr unsigned mexP4CycleBudget(uint32_t elapsedUs) {
    const uint32_t cappedUs = elapsedUs > 10000u ? 10000u : elapsedUs;
    const uint32_t cycles = cappedUs * 4u;
    return static_cast<unsigned>(cycles < 512u ? 512u : cycles);
}
