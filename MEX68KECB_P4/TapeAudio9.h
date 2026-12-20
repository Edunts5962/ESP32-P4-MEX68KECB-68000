#pragma once
#include "WavRead9.h"
#include "Cassette46.h"
#include "P4_ReadOnlySD.h"
#include "P4_Board.h"
#include "P4_Touch.h"
#include <cstdio>
#ifdef ARDUINO_ARCH_ESP32
#include <driver/i2s_std.h>
#include <Wire.h>
#include <esp_heap_caps.h>
#endif
// TX-only, on-demand audio; no DMA allocated at boot; no microphone or SD writes.
namespace TapeAudio9 {
    inline Wav::Info info{
    };
    inline bool playing=false;
    // The caller owns an immutable PSRAM payload until stop().
    inline bool dataMode46=false;
    inline const char* data46=nullptr;
    inline size_t bytes46=0;
    inline uint32_t frame46=0,total46=0,fade46=0;
    inline unsigned volume=40;
    inline uint32_t frames=0;
    inline unsigned startPercent=0, peak=0;
    inline bool inspected=false;
    inline void clearSelection() {
        info={
        };
        frames=0;
        startPercent=0;
        peak=0;
        inspected=false;
    }
    inline char status[96]="STOP";
    inline void msg(const char* s){
        snprintf(status,sizeof status,"%s",s);
        Serial.printf("[AUDIO9] %s\n",status);
    }
#ifdef ARDUINO_ARCH_ESP32
    inline i2s_chan_handle_t tx=nullptr;
    inline bool enabled=false,ampConfigured=false,opened=false;
    inline FIL file{
    };
    inline uint8_t input[1024];
    inline int16_t output[240*2],left=0,right=0;
    inline unsigned inPos=0,inSize=0,pending=0,sent=0,phase=0,drain=0;
    inline uint32_t remaining=0,lastProgress=0;
    inline bool haveSample=false,ended=false,readError=false;
    inline void amp(bool on){
        if(ampConfigured)digitalWrite(Board::AudioAmp,on?HIGH:LOW);
    }
    inline bool wr(uint8_t r,uint8_t v){
        Wire1.beginTransmission(0x18);
        Wire1.write(r);
        Wire1.write(v);
        return Wire1.endTransmission()==0;
    }
    inline void stop(){
        amp(false);
        playing=false;
        dataMode46=false;
        data46=nullptr;
        bytes46=0;
        peak=0;
        if(enabled){
            i2s_channel_disable(tx);
            enabled=false;
        }
        if(tx){
            i2s_del_channel(tx);
            tx=nullptr;
        }
        if(opened){
            f_close(&file);
            opened=false;
        }
        pending=sent=0;
        msg("STOP");
    }
    inline bool begin(){
        // Same ES8311 registers/pins as Southern Cross . Touch owns Wire1.
        if(!Touch::ready()||heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_DMA)<8192){
            msg("Touch/I2C or DMA reserve unavailable");
            return false;
        }
        pinMode(Board::AudioAmp,OUTPUT);
        ampConfigured=true;
        amp(false);
        Wire1.beginTransmission(0x18);
        if(Wire1.endTransmission()!=0){
            msg("ES8311 no ACK");
            return false;
        }
        i2s_chan_config_t cc=I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0,I2S_ROLE_MASTER);
        cc.dma_desc_num=3;
        cc.dma_frame_num=240;
        cc.auto_clear=true;
        if(i2s_new_channel(&cc,&tx,nullptr)!=ESP_OK)return false;
        i2s_std_config_t sc={
        };
        sc.clk_cfg=I2S_STD_CLK_DEFAULT_CONFIG(48000);
        sc.slot_cfg=I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_STEREO);
        sc.gpio_cfg.mclk=(gpio_num_t)Board::AudioMclk;
        sc.gpio_cfg.bclk=(gpio_num_t)Board::AudioBclk;
        sc.gpio_cfg.ws=(gpio_num_t)Board::AudioLrck;
        sc.gpio_cfg.dout=(gpio_num_t)Board::AudioOut;
        sc.gpio_cfg.din=(gpio_num_t)-1;
        if(i2s_channel_init_std_mode(tx,&sc)!=ESP_OK||i2s_channel_enable(tx)!=ESP_OK)return false;
        enabled=true;
        delay(30);
        if(!wr(0x00,0x1f))return false;
        delay(20);
        const uint8_t seq[][2]={
            {
                0x00,0x00
            },{
                0x45,0x00
            },{
                0x01,0x30
            },{
                0x02,0x00
            },{
                0x03,0x10
            },{
                0x16,0x24
            },{
                0x04,0x10
            },{
                0x05,0x00
            },{
                0x0b,0x00
            },{
                0x0c,0x00
            },{
                0x10,0x1f
            },{
                0x11,0x7f
            },{
                0x00,0x80
            },{
                0x01,0x3f
            },{
                0x02,0x00
            },{
                0x05,0x00
            },{
                0x03,0x10
            },{
                0x04,0x10
            },{
                0x07,0x00
            },{
                0x08,0xff
            },{
                0x06,0x03
            },{
                0x09,0x0c
            },{
                0x0a,0x0c
            },{
                0x13,0x10
            },{
                0x1b,0x0a
            },{
                0x1c,0x6a
            },{
                0x17,0xbf
            },{
                0x0e,0x02
            },{
                0x12,0x00
            },{
                0x0d,0x01
            },{
                0x15,0x40
            },{
                0x14,0x1a
            },{
                0x37,0x08
            },{
                0x45,0x00
            },{
                0x31,0x00
            },{
                0x32,0xbf
            }
        };
        for(auto &x:seq)if(!wr(x[0],x[1]))return false;
        return true;
    }
    inline bool inspect(const char* path, unsigned percent) {
        if (playing || percent > 99) return false;
        FIL probe{
        };
        if (!SafeSD::openRead(probe,path)) {
            clearSelection();
            msg("WAV open failed");
            return false;
        }
        auto reader=[&](uint64_t pos,uint8_t* b,unsigned n){
            UINT got=0;
            return f_lseek(&probe,pos)==FR_OK&&f_read(&probe,b,n,&got)==FR_OK&&got==n;
        };
        Wav::Info candidate{
        };
        const bool parsed=Wav::parse(reader,f_size(&probe),candidate);
        const bool closed=f_close(&probe)==FR_OK;
        uint32_t frame=0;
        uint64_t offset=0;
        if (!parsed || !closed || !Wav::seekFrame(candidate,percent,frame,offset)) {
            clearSelection();
            msg("WAV format/read failed");
            return false;
        }
        info=candidate;
        frames=frame;
        startPercent=percent;
        inspected=true;
        msg("WAV ready | PLAY from selected position");
        return true;
    }
    inline bool play(const char* path){
        const unsigned requested=startPercent;
        stop();
        frames=0;
        info={
        };
        inspected=false;
        if(!SafeSD::openRead(file,path)){
            msg("WAV open failed (SD READ)");
            return false;
        }
        opened=true;
        auto reader=[](uint64_t pos,uint8_t* b,unsigned n){
            UINT got=0;
            return f_lseek(&file,pos)==FR_OK&&f_read(&file,b,n,&got)==FR_OK&&got==n;
        };
        uint64_t offset=0;
        if(!Wav::parse(reader,f_size(&file),info)||!Wav::seekFrame(info,requested,frames,offset)||f_lseek(&file,offset)!=FR_OK){
            stop();
            msg("WAV: PCM8/16 mono/stereo 8-48 kHz required");
            return false;
        }
        if(!begin()){
            stop();
            msg("ES8311/I2S init refused or failed");
            return false;
        }
        inspected=true;
        startPercent=0;
        remaining=info.bytes-uint32_t(offset-info.offset);
        inPos=inSize=phase=drain=0;
        haveSample=ended=readError=false;
        lastProgress=millis();
        playing=true;
        msg("PLAY | SD READ | audio only");
        return true;
    }
    inline bool playData46(const char* data,size_t n,uint32_t offsetMs=0) {
        stop();
        const uint32_t duration=Cassette46::duration(n);
        if(!data||!duration||offsetMs>=duration)return false;
        if(!begin()){
            stop();
            msg("FSK audio unavailable (DMA/codec)");
            return false;
        }
        data46=data;
        bytes46=n;
        frame46=offsetMs*48u;
        total46=duration*48u;
        fade46=0;
        pending=sent=drain=0;
        ended=readError=false;
        peak=0;
        lastProgress=millis();
        dataMode46=true;
        playing=true;
        msg("FSK simulation 300 baud | 1200/2400 Hz");
        return true;
    }
    inline bool next(){
        unsigned width=info.bits/8,n=info.channels*width;
        if(inPos+n>inSize){
            unsigned want=remaining<sizeof input?remaining:sizeof input;
            if(want<n)return false;
            UINT got=0;
            if(f_read(&file,input,want,&got)!=FR_OK||got!=want){
                readError=true;
                return false;
            }
            remaining-=got;
            inPos=0;
            inSize=got;
        }
        auto sample=[&](unsigned pos){
            return width==1?int16_t((int(input[pos])-128)*256):int16_t(Wav::u16(input+pos));
        };
        left=sample(inPos);
        right=info.channels==2?sample(inPos+width):left;
        inPos+=n;
        ++frames;
        return true;
    }
    inline void tick(){
        if(!playing)return;
        if(uint32_t(millis()-lastProgress)>1500){
            stop();
            msg("I2S stalled");
            return;
        }
        if(!pending){
            if(ended&&++drain>=8){
                stop();
                msg("END");
                return;
            }
            peak=0;
            for(unsigned i=0;i<240;i++){
                int l=0,r=0;
                if(dataMode46) {
                    if(frame46<total46) {
                        const uint32_t f=frame46++;
                        const uint32_t shifted=f+Cassette46::LeaderMs*48u;
                        if(shifted<total46) {
                            uint32_t gain=fade46<240u?fade46:240u;
                            const uint32_t remaining=total46-shifted;
                            if(remaining<gain)gain=remaining;
                            l=r=Cassette46::sample(data46,bytes46,shifted)*int(gain)/240;
                        }
                        if(fade46<240u)++fade46;
                    }
                    else ended=true;
                }
                else if(!ended){
                    if(!haveSample){
                        haveSample=next();
                        if(!haveSample)ended=true;
                    }
                    if(haveSample){
                        l=left;
                        r=right;
                        phase+=info.rate;
                        if(phase>=48000){
                            phase-=48000;
                            haveSample=false;
                        }
                    }
                }
                const unsigned level=Wav::peakPercent(int16_t(l),int16_t(r));
                if (level>peak) peak=level;
                output[2*i]=int16_t(l*int(volume)/100);
                output[2*i+1]=int16_t(r*int(volume)/100);
            }
            if(readError){
                stop();
                msg("WAV read error");
                return;
            }
            pending=sizeof output;
            sent=0;
        }
        size_t n=0;
        auto e=i2s_channel_write(tx,reinterpret_cast<uint8_t*>(output)+sent,pending-sent,&n,0);
        sent+=n;
        if(n){
            lastProgress=millis();
            amp(volume>0);
        }
        if(sent>=pending)pending=sent=0;
        if(e!=ESP_OK&&e!=ESP_ERR_TIMEOUT){
            stop();
            msg("I2S write error");
        }
    }
#else
    inline void stop(){
        playing=false;
        dataMode46=false;
        data46=nullptr;
        bytes46=0;
        peak=0;
        msg("STOP");
    }
    inline bool playData46(const char*,size_t,uint32_t=0){
        msg("Audio hardware not available on host");
        return false;
    }
    inline bool inspect(const char*, unsigned){
        msg("Audio hardware not available on host");
        return false;
    }
    inline bool play(const char*){
        msg("Audio hardware not available on host");
        return false;
    }
    inline void tick(){
    }
#endif
}
