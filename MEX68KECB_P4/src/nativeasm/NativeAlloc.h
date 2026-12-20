#pragma once
/* Embedded allocator: keep assembler scratch memory off the internal DMA heap.
 * Host builds intentionally retain libc allocations. All assembler C translation
 * units share the same allocator; include this before the generated lexer/parser.
 */
#include <stdlib.h>
#if defined(ESP_PLATFORM)
#include <esp_heap_caps.h>
#define MEX_ASM_CAPS (MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
static inline void* mexAsmMalloc(size_t n){return heap_caps_malloc(n,MEX_ASM_CAPS);}
static inline void* mexAsmCalloc(size_t n,size_t s){return heap_caps_calloc(n,s,MEX_ASM_CAPS);}
static inline void* mexAsmRealloc(void* p,size_t n){return heap_caps_realloc(p,n,MEX_ASM_CAPS);}
static inline void mexAsmFree(void* p){heap_caps_free(p);}
#define malloc mexAsmMalloc
#define calloc mexAsmCalloc
#define realloc mexAsmRealloc
#define free mexAsmFree
#endif
