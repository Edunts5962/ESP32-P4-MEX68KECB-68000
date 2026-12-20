#pragma once
// GUITION JC4880P443C_I_W, schematic V1.0; P4_V3X_DEMO.
// Set to 0 for a serial-only first boot. No peripheral is driven in that mode.
#define P4_ENABLE_DISPLAY 1
#ifndef P4_ENABLE_PPA
#define P4_ENABLE_PPA 1
#endif
// AUTO follows the hardware-proven Southern Cross selection rule.
#ifndef P4_FORCE_QUALIFIED_PPA
#define P4_FORCE_QUALIFIED_PPA 0
#endif
// Optional: install LovyanGFX separately, then set to 1 to test its offscreen sprite.
#define P4_TEST_LOVYANGFX 0
namespace Board {
    constexpr int W = 800, H = 480, NativeW = 480, NativeH = 800;
    constexpr int LcdReset = 5, Backlight = 23, DsiLdo = 3, DsiMv = 2500;
    constexpr int TouchSda = 7, TouchScl = 8, TouchReset = 22, TouchInt = 21;
    constexpr int SdClk = 43, SdCmd = 44, SdD0 = 39, SdD1 = 40, SdD2 = 41, SdD3 = 42;
    constexpr int AudioMclk = 13, AudioBclk = 12, AudioLrck = 10, AudioOut = 9, AudioIn = 48, AudioAmp = 11;
    constexpr unsigned Pixels = W * H, Bytes = Pixels * sizeof(unsigned short);
}

// conservative style single scanout buffer by default.
// Set to 1 to compare the experimental double-buffer path.
#ifndef P4_ENABLE_DOUBLE_FB
#define P4_ENABLE_DOUBLE_FB 0
#endif
// disable for A/B measurement or conservative full-frame rotation.
#ifndef P4_ENABLE_PARTIAL_ROTATION
#define P4_ENABLE_PARTIAL_ROTATION 1
#endif
