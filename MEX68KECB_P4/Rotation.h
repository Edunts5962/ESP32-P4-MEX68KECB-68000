#pragma once
#include <stdint.h>
// Clockwise landscape to portrait: (x,y) -> (h-1-y,x).
inline void rotateCW(const uint16_t *src, uint16_t *dst, int w, int h) {
    // Tiled traversal limits PSRAM cache thrashing.
    for (int by = 0; by < h; by += 16) {
        for (int bx = 0; bx < w; bx += 16) {
            for (int y = by; y < h && y < by + 16; ++y) {
                for (int x = bx; x < w && x < bx + 16; ++x) {
                    dst[x * h + (h - 1 - y)] = src[y * w + x];
                }
            }
        }
    }
}
