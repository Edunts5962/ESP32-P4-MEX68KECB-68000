#pragma once
#include "Machine.h"
struct MemoryWatch
{
    uint32_t address = UINT32_MAX;
    unsigned width = 1;

    bool configure(uint32_t at, unsigned bytes)
    {
        // RAM only, no reset vectors or memory-mapped peripheral side effects.
        if ((bytes != 1 && bytes != 2 && bytes != 4) || at < 8 ||
        !mex_ram_range(at, bytes) || (bytes > 1 && (at & 1)))
        return false;
        address = at;
        width = bytes;
        return true;
    }

    void clear() {
        address = UINT32_MAX;
        width = 1;
    }

    bool read(uint32_t &value) const
    {
        if (address == UINT32_MAX) return false;
        value = 0;
        for (unsigned i = 0; i < width; ++i)
        {
            int byte = mex_peek(address + i);
            if (byte < 0) return false;
            value = (value << 8) | static_cast<unsigned>(byte);
        }
        return true;
    }
};
