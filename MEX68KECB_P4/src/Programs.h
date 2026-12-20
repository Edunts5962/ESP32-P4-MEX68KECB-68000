#pragma once
#include <stddef.h>
#include <stdint.h>
struct Program
{
    const char *fr;
    const char *en;
    const char *goalFr;
    const char *goalEn;
    uint16_t address;
    const uint8_t *bytes;
    size_t size;
    uint32_t watchAddress = 0;
    unsigned watchWidth = 0;
};

extern const Program programs[];
extern const size_t programCount;

inline constexpr unsigned clockProgramIndex = 8;

inline constexpr unsigned classicProgramCount = 15;
inline constexpr unsigned hardwareProgramCount = 5;
inline constexpr unsigned catalogProgramCount = classicProgramCount + hardwareProgramCount;
unsigned catalogProgramIndex(unsigned slot);
