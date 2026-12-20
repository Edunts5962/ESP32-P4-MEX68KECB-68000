#pragma once
#include <stdint.h>
namespace BootDiag131 {
constexpr uint32_t Expected = 16u * 1024u * 1024u;
struct Sample {
    uint32_t configured = 0, physical = 0, jedec = 0;
    int configRc = -1, physicalRc = -1, idRc = -1;
    bool valid() const {
        return configRc == 0 && physicalRc == 0 && idRc == 0 &&
               jedec != 0 && jedec != 0xFFFFFFu;
    }
    bool matches() const {
        return valid() && configured == Expected && physical == Expected;
    }
    bool same(const Sample& b) const {
        return configured == b.configured && physical == b.physical && jedec == b.jedec;
    }
};
struct Report {
    Sample firstValid;
    bool haveValid = false;
    unsigned count = 0, invalid = 0, mismatch = 0, changed = 0;
    void add(const Sample& s) {
        if (s.valid()) {
            if (!haveValid) { firstValid = s; haveValid = true; }
            else if (!firstValid.same(s)) ++changed;
        }
        ++count;
        if (!s.valid()) ++invalid;
        else if (!s.matches()) ++mismatch;
    }
    const char* status() const {
        if (!count) return "NOT_RUN";
        if (changed) return "CHANGED";
        if (invalid) return "READ_ERROR";
        if (mismatch) return "SIZE_MISMATCH";
        return "MATCH";
    }
};
}
