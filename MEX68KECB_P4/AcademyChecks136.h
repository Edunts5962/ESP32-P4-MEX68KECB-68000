#pragma once
#include <stdint.h>
#include "src/Machine.h"
// Reference values transcribed from recette_academy13.cpp. Targets 0..19
// are register IDs; addresses >= $1500 are RAM or modeled PI/T observations.
namespace Academy136 {
    struct Check {
        unsigned target;
        uint32_t mask, expected;
    };
    struct Lesson {
        unsigned count;
        Check checks[4];
    };
    static constexpr Lesson lessons[] = {
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000005u
                }
            }
        }, // 01
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000000u
                }, {
                    MEX_D1, 0x0000FFFFu, 0x0000FFFFu
                }
            }
        }, // 02
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000003u
                }
            }
        }, // 03
        {
            4, {
                {
                    0x1500, 0x000000FFu, 0x00000012u
                }, {
                    0x1501, 0x000000FFu, 0x00000034u
                }, {
                    0x1502, 0x000000FFu, 0x00000056u
                }, {
                    0x1503, 0x000000FFu, 0x00000078u
                }
            }
        }, // 04
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x0000001Eu
                }
            }
        }, // 05
        {
            1, {
                {
                    MEX_D1, 0xFFFFFFFFu, 0x00000001u
                }
            }
        }, // 06
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000008u
                }, {
                    MEX_A7, 0xFFFFFFFFu, 0x00007F00u
                }
            }
        }, // 07
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x0000002Au
                }, {
                    MEX_A7, 0xFFFFFFFFu, 0x00007F00u
                }
            }
        }, // 08
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0xFFFFFFFBu
                }
            }
        }, // 09
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x1234ABCDu
                }
            }
        }, // 10
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000004u
                }, {
                    0x2800, 0x000000FFu, 0x00000004u
                }
            }
        }, // 11
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x0000002Au
                }, {
                    0x2800, 0x000000FFu, 0x0000002Au
                }
            }
        }, // 12
        {
            3, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00001234u
                }, {
                    0x2800, 0x000000FFu, 0x00000012u
                }, {
                    0x2801, 0x000000FFu, 0x00000034u
                }
            }
        }, // 13
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x12345678u
                }, {
                    0x2803, 0x000000FFu, 0x00000078u
                }
            }
        }, // 14
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x0000000Au
                }
            }
        }, // 15
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000052u
                }
            }
        }, // 16
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x000000AAu
                }
            }
        }, // 17
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x000000AAu
                }
            }
        }, // 18
        {
            2, {
                {
                    MEX_SR, 0x00000004u, 0x00000004u
                }, {
                    MEX_D0, 0xFFFFFFFFu, 0x00000004u
                }
            }
        }, // 19
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000000u
                }, {
                    MEX_SR, 0x00000004u, 0x00000000u
                }
            }
        }, // 20
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000000u
                }
            }
        }, // 21
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0xFFFFFFFCu
                }
            }
        }, // 22
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000007u
                }
            }
        }, // 23
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000007u
                }
            }
        }, // 24
        {
            1, {
                {
                    MEX_D1, 0xFFFFFFFFu, 0x000000FFu
                }
            }
        }, // 25
        {
            2, {
                {
                    0x2800, 0x000000FFu, 0x0000002Au
                }, {
                    MEX_A0, 0xFFFFFFFFu, 0x00002800u
                }
            }
        }, // 26
        {
            2, {
                {
                    0x2800, 0x000000FFu, 0x00000009u
                }, {
                    MEX_A0, 0xFFFFFFFFu, 0x00002801u
                }
            }
        }, // 27
        {
            3, {
                {
                    0x2800, 0x000000FFu, 0x00000000u
                }, {
                    0x2801, 0x000000FFu, 0x00000011u
                }, {
                    MEX_A0, 0xFFFFFFFFu, 0x00002800u
                }
            }
        }, // 28
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x0000000Cu
                }
            }
        }, // 29
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0xFFFFFFFBu
                }
            }
        }, // 30
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000054u
                }
            }
        }, // 31
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0xFFFFFFD6u
                }
            }
        }, // 32
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00050004u
                }
            }
        }, // 33
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000018u
                }
            }
        }, // 34
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000007u
                }
            }
        }, // 35
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000021u
                }
            }
        }, // 36
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000020u
                }
            }
        }, // 37
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x0000000Bu
                }
            }
        }, // 38
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000005u
                }
            }
        }, // 39
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0xFFFFFF80u
                }
            }
        }, // 40
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000006u
                }, {
                    MEX_D1, 0x0000FFFFu, 0x0000FFFFu
                }
            }
        }, // 41
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000003u
                }, {
                    MEX_D1, 0xFFFFFFFFu, 0x00000007u
                }
            }
        }, // 42
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000008u
                }
            }
        }, // 43
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x0000002Au
                }, {
                    MEX_A7, 0xFFFFFFFFu, 0x00007FF0u
                }
            }
        }, // 44
        {
            1, {
                {
                    MEX_USP, 0xFFFFFFFFu, 0x00007000u
                }
            }
        }, // 45
        {
            2, {
                {
                    MEX_A6, 0xFFFFFFFFu, 0x00006000u
                }, {
                    MEX_A7, 0xFFFFFFFFu, 0x00007FF0u
                }
            }
        }, // 46
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000002u
                }, {
                    MEX_A7, 0xFFFFFFFFu, 0x00007FF0u
                }
            }
        }, // 47
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000008u
                }
            }
        }, // 48
        {
            1, {
                {
                    MEX_A1, 0xFFFFFFFFu, 0x00002806u
                }
            }
        }, // 49
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00002800u
                }, {
                    MEX_A7, 0xFFFFFFFFu, 0x00007FF0u
                }
            }
        }, // 50
        {
            3, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x0000000Bu
                }, {
                    MEX_D1, 0xFFFFFFFFu, 0x00000016u
                }, {
                    MEX_A7, 0xFFFFFFFFu, 0x00007FF0u
                }
            }
        }, // 51
        {
            1, {
                {
                    MEX_SR, 0x0000001Fu, 0x00000004u
                }
            }
        }, // 52
        {
            1, {
                {
                    MEX_SR, 0xFFFFFFFFu, 0x00002700u
                }
            }
        }, // 53
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x000000A5u
                }, {
                    0x10011, 0x000000FFu, 0x000000A5u
                }
            }
        }, // 54
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000000u
                }
            }
        }, // 55
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x000000A5u
                }, {
                    0x10013, 0x000000FFu, 0x000000A5u
                }
            }
        }, // 56
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000000u
                }
            }
        }, // 57
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x000000A5u
                }, {
                    0x10019, 0x000000FFu, 0x000000A5u
                }
            }
        }, // 58
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000000u
                }
            }
        }, // 59
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x000000A0u
                }, {
                    0x10011, 0x000000FFu, 0x000000A0u
                }
            }
        }, // 60
        {
            2, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000040u
                }, {
                    0x1000b, 0x000000FFu, 0x00000040u
                }
            }
        }, // 61
        {
            3, {
                {
                    0x10027, 0x000000FFu, 0x00000012u
                }, {
                    0x10029, 0x000000FFu, 0x00000034u
                }, {
                    0x1002b, 0x000000FFu, 0x00000056u
                }
            }
        }, // 62
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000003u
                }
            }
        }, // 63
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0xFFFFFFFFu
                }
            }
        }, // 64
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0xFFFFFF80u
                }
            }
        }, // 65
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x56781234u
                }
            }
        }, // 66
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000004u
                }
            }
        }, // 67
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0xFFFFFFFEu
                }
            }
        }, // 68
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000020u
                }
            }
        }, // 69
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x0000001Fu
                }
            }
        }, // 70
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000000u
                }
            }
        }, // 71
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0xFFFFFFD6u
                }
            }
        }, // 72
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00020003u
                }
            }
        }, // 73
        {
            1, {
                {
                    MEX_D0, 0xFFFFFFFFu, 0x00000037u
                }
            }
        }, // 74
    };
    static_assert(sizeof(lessons)/sizeof(lessons[0]) == 74, "Academy size");
    inline bool matches(const Check& c, uint32_t& actual) {
        if (c.target <= MEX_SSP) actual = mex_reg(MexRegister(c.target));
        else {
            const int value = mex_peek(c.target);
            if (value < 0) {
                actual = UINT32_MAX;
                return false;
            }
            actual = uint32_t(value);
        }
        actual &= c.mask;
        return actual == c.expected;
    }
    struct Progress {
        bool passed[74]{
        };
        unsigned count() const {
            unsigned n=0;
            for (bool b:passed) if(b) ++n;
            return n;
        }
        void record(unsigned index) {
            if(index<74) passed[index]=true;
        }
    };
}
