#pragma once
#include <stdint.h>
namespace DisassemblyNav24 {
    constexpr unsigned Last = 0xfffffeu;
    // Navigation history, not execution history. Revalidate every byte before reuse.
    struct History {
        struct Edge {
            unsigned from, to;
            uint8_t bytes[10];
        };
        Edge edges[32]{
        };
        unsigned count = 0;
        void clear() {
            count = 0;
        }
        template<class Peek> void remember(unsigned from, unsigned to, Peek peek) {
            if (to <= from || to-from > 10 || ((to-from)&1u)) {
                clear();
                return;
            }
            if (count && edges[count-1].to != from) clear();
            Edge e{
            };
            e.from=from;
            e.to=to;
            for (unsigned i=0;i<to-from;++i) {
                int b=peek(from+i);
                if (b<0) {
                    clear();
                    return;
                }
                e.bytes[i]=uint8_t(b);
            }
            if (count==32) {
                for (unsigned i=1;i<32;++i) edges[i-1]=edges[i];
                --count;
            }
            edges[count++]=e;
        }
        template<class Peek> bool previous(unsigned at, unsigned& result, Peek peek) {
            if (!count || edges[count-1].to != at) {
                clear();
                return false;
            }
            const Edge& e=edges[count-1];
            for (unsigned i=0;i<e.to-e.from;++i) {
                if (peek(e.from+i)!=e.bytes[i]) {
                    clear();
                    return false;
                }
            }
            result=e.from;
            --count;
            return true;
        }
    };
    // Only accept a unique source-verified start which decodes to the current address.
    template<class Decode, class Mapped> bool sourcePrevious(unsigned at, unsigned& result, Decode decode, Mapped mapped) {
        unsigned matches=0;
        for (unsigned n=2;n<=10 && n<=at;n+=2) {
            const unsigned p=at-n;
            if (mapped(p) && decode(p)==n) {
                result=p;
                ++matches;
            }
        }
        return matches==1;
    }
}
