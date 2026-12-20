#pragma once
#include <stdint.h>
inline int esp_flash_get_size(void*,uint32_t* n){*n=16777216;return 0;}
inline int esp_flash_get_physical_size(void*,uint32_t* n){*n=16777216;return 0;}

inline int esp_flash_read_id(void*,uint32_t* n){*n=0x1840ef;return 0;}
