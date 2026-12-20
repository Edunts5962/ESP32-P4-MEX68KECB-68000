#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>
namespace Workflow32 {
    struct Assembly {
        uint32_t revision = 1;
        uint32_t built = 0;
        uint32_t saved = 0;
        uint32_t loaded = 0;
        bool known = false;

        void edited() {
            if (++revision == 0) {
                revision = 1;
                saved = loaded = 0;
            }
            built = 0;
        }
        void assembled(bool ok) {
            built = ok ? revision : 0;
        }
        void stored() {
            saved = revision;
        }
        bool canLoad() const {
            return built == revision;
        }
        void installed() {
            loaded = revision;
            known = true;
        }
        void forget() {
            known = false;
            loaded = 0;
        }
        bool matches() const {
            return known && loaded == revision;
        }
        bool modified() const {
            return saved != revision;
        }
    };
    // Proposed copy is never a guarantee of availability. The storage layer alone
    // decides whether a destination is free, and still performs verified publication.
    inline void copyName(char* out, size_t cap, bool basic, uint32_t stamp) {
        snprintf(out, cap, "COPIE%08lX.%s", (unsigned long)stamp, basic ? "BAS" : "ASM");
    }
}
