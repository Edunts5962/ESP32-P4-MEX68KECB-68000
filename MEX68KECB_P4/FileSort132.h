#pragma once
#include <algorithm>
#include <cstring>
#include <strings.h>
namespace FileSort132 {
    constexpr unsigned Limit = 512;
    enum Mode : unsigned {
        Original, Name, Size };
    // Directories first, then size (optional), then case-insensitive name and exact tie-break.
    template<class Entry> void sort(Entry* entries, unsigned count, Mode mode) {
        if (mode == Original || count < 2) return;
        std::sort(entries, entries + count, [mode](const Entry& a, const Entry& b) {
            if (a.directory != b.directory) return a.directory;
            if (mode == Size && !a.directory && a.bytes != b.bytes) return a.bytes < b.bytes;
            const int cmp = strcasecmp(a.name, b.name);
            return cmp ? cmp < 0 : strcmp(a.name, b.name) < 0;
        });
    }
}
