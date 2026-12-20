#pragma once
#include "AsmProject.h"
inline constexpr size_t AsmDraftS19Max = ((AsmProject::Capacity * 4 + 15) / 16) * 43 + 12;

// Export the assembled tactile draft, not arbitrary CPU memory. S1 records
// carry at most 16 bytes; S9 identifies the original entry address.
inline bool asmDraftS19(const AsmProject &project, char *out, size_t capacity)
{
    if (!out || !capacity) return false;
    out[0] = 0;
    AsmProject::Image image;
    if (project.assemble(image)) return false;
    size_t used = 0;
    for (unsigned offset = 0; offset < image.size; offset += 16)
    {
        unsigned count = image.size - offset;
        if (count > 16) count = 16;
        unsigned address = project.origin() + offset;
        unsigned sum = count + 3 + (address >> 8) + (address & 255);
        int n = snprintf(out + used, capacity - used, "S1%02X%04X", count + 3, address);
        if (n < 0 || size_t(n) >= capacity - used) return false;
        used += n;
        for (unsigned i = 0; i < count; ++i)
        {
            unsigned byte = image.bytes[offset + i];
            sum += byte;
            n = snprintf(out + used, capacity - used, "%02X", byte);
            if (n < 0 || size_t(n) >= capacity - used) return false;
            used += n;
        }
        n = snprintf(out + used, capacity - used, "%02X\n", (~sum) & 255);
        if (n < 0 || size_t(n) >= capacity - used) return false;
        used += n;
    }
    unsigned address = project.origin();
    const int n = snprintf(out + used, capacity - used, "S903%04X%02X\n", address,
    (~(3 + (address >> 8) + (address & 255))) & 255);
    return n >= 0 && size_t(n) < capacity - used;
}
