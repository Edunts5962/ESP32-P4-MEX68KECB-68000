#pragma once
#include "FileBrowser7.h"
#include <strings.h>
// Volatile path catalogues. No filesystem writes and no automatic scan.
namespace FileShortcuts1321 {
    constexpr unsigned Limit = 12;
    struct Item {
        char path[FileBrowser7::PathSize]{
        };
        uint64_t bytes = 0;
    };
    struct List {
        Item items[Limit]{
        };
        unsigned count = 0;
        int find(const char* path) const {
            for (unsigned i = 0; i < count; ++i)
            if (!strcasecmp(items[i].path, path)) return int(i);
            return -1;
        }
        void remove(unsigned i) {
            if (i >= count) return;
            for (; i + 1 < count; ++i) items[i] = items[i+1];
            items[--count] = Item{
            };
        }
        bool push(const char* path, uint64_t bytes, bool evict) {
            if (!path || path[0] != '/' || strlen(path) >= sizeof(Item::path) ||
            !FileBrowser7::component(strrchr(path, '/')+1)) return false;
            const int old = find(path);
            if (old >= 0) remove(unsigned(old));
            if (count == Limit) {
                if (!evict) return false;
                remove(count-1);
            }
            for (unsigned i = count; i > 0; --i) items[i] = items[i-1];
            snprintf(items[0].path, sizeof items[0].path, "%s", path);
            items[0].bytes = bytes;
            ++count;
            return true;
        }
    };
    inline bool matches(const char* name, const char* query) {
        if (!name || !query || !*query) return false;
        const size_t n = strlen(query);
        for (; *name; ++name) if (!strncasecmp(name, query, n)) return true;
        return false;
    }
}
