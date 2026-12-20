#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define MEX_ASM_BASE 0x900u
#define MEX_ASM_RAM (0x8000u-MEX_ASM_BASE)
#define MEX_ASM_MASK ((MEX_ASM_RAM+7)/8)
    typedef struct {
        unsigned entry, span, bytes, line;
        char error[256];
    }
    MexAsmResult;
    /* No filesystem or emulator access. Caller supplies RAM-sized buffers. */
    int mex_assemble_text_mapped(const char* source, uint8_t* data, uint8_t* seen, MexAsmResult* result, uint16_t* map, unsigned count);
    int mex_assemble_text(const char* source, uint8_t* data, uint8_t* seen, MexAsmResult* result);
#ifdef __cplusplus
}
#endif
