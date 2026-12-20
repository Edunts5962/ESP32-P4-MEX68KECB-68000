#pragma once
#include "CapturePolicy59.h"
#include <cstdlib>
#if (defined(ARDUINO_ARCH_ESP32) || defined(MEX_CAPTURE_TEST59)) && __has_include("driver/jpeg_encode.h")
#include "driver/jpeg_encode.h"
#define MEX_JPEG59 1
#else
#define MEX_JPEG59 0
#endif
namespace Capture59 {
    constexpr unsigned X=628,Y=2,W=88,H=46,Width=800,Height=480;
    constexpr size_t Raw=Width*Height*2;
    // Stop at x=718, where the right navigation menu starts; no overlap.
    inline bool hit(int x,int y){
        return x>=int(X)-6&&x<718&&y>=0&&y<48;
    }
    inline bool gesture(int ax,int ay,int bx,int by){
        return hit(ax,ay)&&abs(bx-ax)<=45&&abs(by-ay)<=45;
    }
    inline void patch(uint16_t* dst,const uint16_t* src,bool restore){
        for(unsigned y=0;y<H;++y){
            if(restore)memcpy(dst+(Y+y)*Width+X,src+y*W,W*2);
            else memcpy(dst+y*W,src+(Y+y)*Width+X,W*2);
        }
    }
    inline bool available(){
        return MEX_JPEG59!=0;
    }
    inline const char* encodeError59="JPEG unavailable";
    inline int encodeCode59=0;
#if MEX_JPEG59
    inline bool encode(const uint16_t* frame,const uint16_t* background,uint8_t*& output,size_t& n){
        output=nullptr;
        n=0;
        encodeCode59=0;
        encodeError59="JPEG frame missing";
        if(!frame||!background)return false;
        jpeg_encode_memory_alloc_cfg_t inCfg={
        },outCfg={
        };
        inCfg.buffer_direction=JPEG_ENC_ALLOC_INPUT_BUFFER;
        outCfg.buffer_direction=JPEG_ENC_ALLOC_OUTPUT_BUFFER;
        size_t inCap=0,outCap=0;
        auto* input=static_cast<uint8_t*>(jpeg_alloc_encoder_mem(Raw,&inCfg,&inCap));
        auto* jpg=static_cast<uint8_t*>(jpeg_alloc_encoder_mem(MaxJpeg,&outCfg,&outCap));
        bool ok=false;
        jpeg_encoder_handle_t handle=nullptr;
        encodeError59="JPEG memory allocation";
        if(input&&jpg&&inCap>=Raw&&outCap>=MaxJpeg){
            memcpy(input,frame,Raw);
            patch(reinterpret_cast<uint16_t*>(input),background,true);
            jpeg_encode_engine_cfg_t engine={
            };
            engine.timeout_ms=500;
            encodeError59="JPEG engine init";
            encodeCode59=jpeg_new_encoder_engine(&engine,&handle);
            if(encodeCode59==ESP_OK){
                jpeg_encode_cfg_t cfg={
                };
                cfg.src_type=JPEG_ENCODE_IN_FORMAT_RGB565;
                cfg.sub_sample=JPEG_DOWN_SAMPLING_YUV444;
                cfg.image_quality=95;
                cfg.width=Width;
                cfg.height=Height;
                uint32_t used=0;
                encodeError59="JPEG encode";
                encodeCode59=jpeg_encoder_process(handle,&cfg,input,Raw,jpg,outCap,&used);
                ok=encodeCode59==ESP_OK&&jpeg(jpg,used);
                if(encodeCode59==ESP_OK&&!ok)encodeError59="JPEG invalid output";
                jpeg_del_encoder_engine(handle);
                if(ok)n=used;
            }
        }
        free(input);
        if(ok)output=jpg;
        else free(jpg);
        return ok;
    }
#else
    inline bool encode(const uint16_t*,const uint16_t*,uint8_t*& out,size_t& n){
        out=nullptr;
        n=0;
        return false;
    }
#endif
}
