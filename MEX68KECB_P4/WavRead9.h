#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
namespace Wav {
    struct Info {
        uint32_t rate=0,offset=0,bytes=0;
        uint16_t channels=0,bits=0;
    };
    // All arithmetic is explicitly sized; uint32_t need not be unsigned int on ESP32-P4.
    inline uint32_t frameCount(const Info& info) {
        if (!info.channels || (info.bits != 8 && info.bits != 16)) return 0;
        return info.bytes / (uint32_t(info.bits / 8u) * info.channels);
    }
    inline unsigned progressWidth(const Info& info, uint32_t frames, unsigned width) {
        const uint32_t total = frameCount(info);
        if (!total) return 0;
        const uint32_t played = frames < total ? frames : total;
        return static_cast<unsigned>(uint64_t(width) * played / total);
    }
    // Seek by whole PCM frames, never into a sample or beyond data.
    inline bool seekFrame(const Info& info, unsigned percent, uint32_t& frame, uint64_t& offset) {
        const uint32_t total = frameCount(info);
        if (!total || percent > 99) return false;
        frame = uint32_t(uint64_t(total) * percent / 100u);
        offset = uint64_t(info.offset) + uint64_t(frame) * info.channels * (info.bits / 8u);
        return true;
    }
    inline unsigned peakPercent(int16_t left, int16_t right) {
        const int l = left < 0 ? -int(left) : int(left);
        const int r = right < 0 ? -int(right) : int(right);
        return unsigned((l > r ? l : r) * 100 / 32768);
    }
    inline uint16_t u16(const uint8_t*p){
        return uint16_t(p[0])|(uint16_t(p[1])<<8);
    }
    inline uint32_t u32(const uint8_t*p){
        return uint32_t(u16(p))|(uint32_t(u16(p+2))<<16);
    }
    // Reader must read exactly n bytes at offset, without modifying the source.
    template<class Reader> bool parse(Reader read,uint64_t size,Info &out){
        out={
        };
        uint8_t b[16];
        if(size<12||!read(0,b,12)||memcmp(b,"RIFF",4)||memcmp(b+8,"WAVE",4))return false;
        uint64_t end=uint64_t(u32(b+4))+8;
        if(end>size||end<12)return false;
        bool fmt=false;
        Info info;
        for(uint64_t pos=12, chunks=0;pos+8<=end&&chunks<128;++chunks){
            if(!read(pos,b,8))return false;
            uint32_t n=u32(b+4);
            uint64_t next=pos+8+uint64_t(n)+(n&1u);
            if(next>end)return false;
            if(!memcmp(b,"fmt ",4)){
                if(n<16||!read(pos+8,b,16)||u16(b)!=1||(u16(b+14)!=16&&u16(b+14)!=8))return false;
                info.channels=u16(b+2);
                info.rate=u32(b+4);
                info.bits=u16(b+14);
                if((info.channels!=1&&info.channels!=2)||info.rate<8000||info.rate>48000||u16(b+12)!=info.channels*(info.bits/8)||u32(b+8)!=info.rate*info.channels*(info.bits/8))return false;
                fmt=true;
            }
            else if(!memcmp(b,"data",4)&&fmt){
                if(!n||n%(info.channels*(info.bits/8))||pos+8>UINT32_MAX)return false;
                info.offset=uint32_t(pos+8);
                info.bytes=n;
                out=info;
                return true;
            }
            pos=next;
        }
        return false;
    }
}
