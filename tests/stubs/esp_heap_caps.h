#pragma once
#include <cstdlib>
#define MALLOC_CAP_DMA 1
#define MALLOC_CAP_INTERNAL 2
inline void*heap_caps_malloc(size_t n,int){return malloc(n);}inline void heap_caps_free(void*p){free(p);}
#define MALLOC_CAP_SPIRAM 4
#define MALLOC_CAP_8BIT 8

inline void*heap_caps_aligned_alloc(size_t a,size_t n,int){void*p=nullptr;return posix_memalign(&p,a,n)?nullptr:p;}

inline size_t testHeapFree=128u*1024,testHeapLargest=64u*1024;
inline size_t heap_caps_get_free_size(int){return testHeapFree;}
inline size_t heap_caps_get_largest_free_block(int){return testHeapLargest;}

inline size_t heap_caps_get_total_size(int){return 512u*1024;}

inline size_t heap_caps_get_minimum_free_size(int){return testHeapFree;}
