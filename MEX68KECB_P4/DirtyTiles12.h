#pragma once
#include <stdint.h>
#include <cstring>
#include "P4_Board.h"
// Track which 32x16 logical tiles each scanout buffer still needs.
// A buffer can be two (or more) submissions behind the logical canvas.
namespace DirtyTiles12 {
    constexpr unsigned TW = 32, TH = 16;
    constexpr unsigned NX = Board::W / TW, NY = Board::H / TH;
    constexpr unsigned Count = NX * NY;
    static_assert(Board::W % TW == 0 && Board::H % TH == 0, "Whole tiles required");
    struct Mask {
        bool bits[Count]{
        };
        void all() {
            memset(bits, 1, sizeof bits);
        }
        void clear() {
            memset(bits, 0, sizeof bits);
        }
        unsigned count() const {
            unsigned n = 0;
            for (bool b : bits) n += b;
            return n;
        }
        void merge(const Mask& other) {
            for (unsigned i = 0; i < Count; ++i) bits[i] |= other.bits[i];
        }
    };
    inline Mask difference(const uint16_t* old, const uint16_t* next) {
        Mask result;
        for (unsigned ty = 0; ty < NY; ++ty) {
            for (unsigned tx = 0; tx < NX; ++tx) {
                for (unsigned y = ty * TH; y < (ty + 1) * TH; ++y) {
                    const unsigned offset = y * Board::W + tx * TW;
                    if (memcmp(old + offset, next + offset, TW * sizeof(uint16_t))) {
                        result.bits[ty * NX + tx] = true;
                        break;
                    }
                }
            }
        }
        return result;
    }
    inline void rotate(const Mask& mask, const uint16_t* src, uint16_t* dst) {
        for (unsigned i = 0; i < Count; ++i) {
            if (!mask.bits[i]) continue;
            const unsigned x0 = (i % NX) * TW, y0 = (i / NX) * TH;
            for (unsigned y = y0; y < y0 + TH; ++y)
            for (unsigned x = x0; x < x0 + TW; ++x)
            dst[x * Board::H + Board::H - 1 - y] = src[y * Board::W + x];
        }
    }
    inline void remember(const Mask& changed, uint16_t* old, const uint16_t* next) {
        for (unsigned i = 0; i < Count; ++i) {
            if (!changed.bits[i]) continue;
            const unsigned x0 = (i % NX) * TW, y0 = (i / NX) * TH;
            for (unsigned y = y0; y < y0 + TH; ++y) {
                const unsigned offset = y * Board::W + x0;
                memcpy(old + offset, next + offset, TW * sizeof(uint16_t));
            }
        }
    }
}
