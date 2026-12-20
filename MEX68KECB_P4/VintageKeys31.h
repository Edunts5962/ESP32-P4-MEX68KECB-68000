#pragma once
#include <cstring>
namespace Vintage31 {
    constexpr unsigned Cells = 40;
    constexpr unsigned Pages = 3;
    static constexpr const char* Tutor = "1234567890QWERTYUIOPASDFGHJKL.ZXCVBNM$;-";
    static constexpr const char* Basic = "1234567890QWERTYUIOPASDFGHJKL=ZXCVBNM+\"-";
    static constexpr const char* Symbols = "()+-*/=<>,.;:$#%&!?\"'[]{}@^_\\|`~";
    static constexpr const char* Lower = "qwertyuiopasdfghjklzxcvbnm";
    inline char key(bool basic, unsigned page, unsigned index) {
        const char* layout = page == 0 ? (basic ? Basic : Tutor) : page == 1 ? Symbols : page == 2 ? Lower : "";
        return index < std::strlen(layout) ? layout[index] : 0;
    }
    inline const char* nextLabel(unsigned page) {
        return page == 0 ? "SYM" : page == 1 ? "abc" : "ABC";
    }
    // Documented TUTOR section 3.3, explicit serial controls in ASCII mode.
    struct Control {
        const char* label;
        unsigned char code;
    };
    static constexpr Control Controls[] = {
        {
            "Ctrl-H",8
        },{
            "DEL",127
        },{
            "Ctrl-X",24
        },{
            "Ctrl-D",4
        },{
            "Ctrl-W",23
        }
    };
    constexpr unsigned ControlCount = sizeof(Controls)/sizeof(Controls[0]);
    // Returns -1 for gaps and outside the keyboard. Drawing uses the same dimensions.
    inline int hit(int x, int y, int top, int pitch, int height) {
        if (x < 20 || x >= 780 || y < top || y >= top + pitch * 4) return -1;
        if ((x - 20) % 76 >= 72 || (y - top) % pitch >= height) return -1;
        return ((y - top) / pitch) * 10 + (x - 20) / 76;
    }
}
