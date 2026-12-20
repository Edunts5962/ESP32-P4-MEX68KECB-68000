#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>
using jpeg_encoder_handle_t=void*;
constexpr int ESP_OK=0;
enum {JPEG_ENC_ALLOC_INPUT_BUFFER,JPEG_ENC_ALLOC_OUTPUT_BUFFER,JPEG_ENCODE_IN_FORMAT_RGB565,JPEG_DOWN_SAMPLING_YUV444};
struct jpeg_encode_memory_alloc_cfg_t{int buffer_direction;};
struct jpeg_encode_engine_cfg_t{int intr_priority;int timeout_ms;};
struct jpeg_encode_cfg_t{uint32_t width,height;int src_type,sub_sample;uint32_t image_quality;};
namespace JpegMock59 {inline std::vector<uint8_t> input;inline bool fail=false;inline unsigned allocs=0;}
inline void* jpeg_alloc_encoder_mem(size_t n,const jpeg_encode_memory_alloc_cfg_t*,size_t* actual){++JpegMock59::allocs;*actual=n;return malloc(n);}
inline int jpeg_new_encoder_engine(const jpeg_encode_engine_cfg_t* cfg,jpeg_encoder_handle_t* h){if(cfg->timeout_ms!=500)return -1;*h=(void*)1;return 0;}
inline int jpeg_del_encoder_engine(jpeg_encoder_handle_t){return 0;}
inline int jpeg_encoder_process(jpeg_encoder_handle_t,const jpeg_encode_cfg_t* cfg,const uint8_t* src,uint32_t len,uint8_t* dest,uint32_t cap,uint32_t* n){
    if(JpegMock59::fail||cfg->width!=800||cfg->height!=480||cfg->image_quality!=95||cfg->src_type!=JPEG_ENCODE_IN_FORMAT_RGB565||cfg->sub_sample!=JPEG_DOWN_SAMPLING_YUV444||len!=768000||cap<4)return -1;
    JpegMock59::input.assign(src,src+len);const uint8_t marker[]={255,216,255,217};memcpy(dest,marker,4);*n=4;return 0;
}
