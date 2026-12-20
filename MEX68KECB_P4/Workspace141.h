#pragma once
#include "FileShortcuts1321.h"
#include <stdint.h>
#include <cstring>
// Independent, versioned FFat records. No native struct layout on disk.
namespace Workspace141 {
    constexpr unsigned Groups = 3, FirstKey = 14, Lessons = 74;
    constexpr size_t Header = 8, Entry = FileBrowser7::PathSize + 8;
    constexpr size_t Max = Header + FileShortcuts1321::Limit * Entry;
    constexpr uint32_t QuietMs = 3000, IntervalMs = 10000;
    inline bool pathValid(const char* path) {
        if (!path || path[0] != '/' || !path[1]) return false;
        const char* p = path + 1;
        while (*p) {
            const char* end = strchr(p, '/');
            const size_t n = end ? size_t(end-p) : strlen(p);
            if (!n || n > 255) return false;
            char component[256];
            memcpy(component, p, n);
            component[n] = 0;
            if (!FileBrowser7::component(component)) return false;
            if (!end) return true;
            p = end + 1;
        }
        return false;
    }
    inline void header(uint8_t* out, unsigned group, unsigned count) {
        memcpy(out, "WS14", 4);
        out[4]=1;
        out[5]=uint8_t(group);
        out[6]=uint8_t(count);
        out[7]=0;
    }
    inline bool validHeader(const uint8_t* data, size_t n, unsigned group) {
        return n >= Header && !memcmp(data,"WS14",4) && data[4]==1 &&
        data[5]==group && data[7]==0;
    }
    inline size_t encodeList(unsigned group, const FileShortcuts1321::List& list, uint8_t* out) {
        if (group>1 || list.count>FileShortcuts1321::Limit) return 0;
        header(out,group,list.count);
        for (unsigned i=0;i<list.count;++i) {
            const auto& item=list.items[i];
            if (!memchr(item.path,0,sizeof item.path) || !pathValid(item.path)) return 0;
            uint8_t* p=out+Header+i*Entry;
            memset(p,0,Entry);
            memcpy(p,item.path,strlen(item.path));
            for (unsigned j=0;j<8;++j) p[FileBrowser7::PathSize+j]=uint8_t(item.bytes>>(8*j));
        }
        return Header+list.count*Entry;
    }
    inline bool decodeList(unsigned group, const uint8_t* data, size_t n, FileShortcuts1321::List& list) {
        if (group>1 || !validHeader(data,n,group)) return false;
        const unsigned count=data[6];
        if (count>FileShortcuts1321::Limit || n!=Header+count*Entry) return false;
        // Validate all entries before changing live state, including duplicates.
        for (unsigned i=0;i<count;++i) {
            const char* p=reinterpret_cast<const char*>(data+Header+i*Entry);
            if (!memchr(p,0,FileBrowser7::PathSize) || !pathValid(p)) return false;
            for (unsigned j=0;j<i;++j)
            if (!strcasecmp(p,reinterpret_cast<const char*>(data+Header+j*Entry))) return false;
        }
        for (unsigned i=0;i<count;++i) {
            const uint8_t* p=data+Header+i*Entry;
            auto& item=list.items[i];
            memset(item.path,0,sizeof item.path);
            memcpy(item.path,p,strlen(reinterpret_cast<const char*>(p)));
            item.bytes=0;
            for (unsigned j=0;j<8;++j) item.bytes|=uint64_t(p[FileBrowser7::PathSize+j])<<(8*j);
        }
        for (unsigned i=count;i<FileShortcuts1321::Limit;++i) list.items[i]=FileShortcuts1321::Item{
        };
        list.count=count;
        return true;
    }
    inline size_t encodeProgress(const bool* passed,uint8_t* out) {
        header(out,2,Lessons);
        for(unsigned i=0;i<Lessons;++i) out[Header+i]=passed[i]?1:0;
        return Header+Lessons;
    }
    inline bool decodeProgress(const uint8_t* data,size_t n,bool* passed) {
        if(!validHeader(data,n,2)||data[6]!=Lessons||n!=Header+Lessons) return false;
        for(unsigned i=0;i<Lessons;++i) if(data[Header+i]>1) return false;
        for(unsigned i=0;i<Lessons;++i) passed[i]=data[Header+i]!=0;
        return true;
    }
    struct Pending {
        unsigned mask=0, failed=0, restored=0, cursor=0;
        uint32_t changedAt=0, attemptAt=0;
        void mark(unsigned group,uint32_t now) {
            if(group<Groups){
                mask|=1u<<group;
                changedAt=now;
            }
        }
        int next(uint32_t now,bool safe,uint32_t lastFlash) const {
            if(!safe||!mask||uint32_t(now-changedAt)<QuietMs||
            uint32_t(now-attemptAt)<IntervalMs||uint32_t(now-lastFlash)<IntervalMs) return -1;
            for(unsigned i=0;i<Groups;++i) {
                const unsigned group=(cursor+i)%Groups;
                if(mask&(1u<<group)) return int(group);
            }
            return -1;
        }
        void result(unsigned group,uint32_t now,bool ok) {
            attemptAt=now;
            cursor=(group+1)%Groups;
            if(ok){
                mask&=~(1u<<group);
                failed&=~(1u<<group);
            }
            else failed|=1u<<group;
        }
    };
}
