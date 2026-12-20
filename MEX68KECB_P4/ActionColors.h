#pragma once
#include <cstring>
#include "gfx.h"
namespace ActionColors {
inline uint16_t color(const char* label,uint16_t fallback){
    using gfx::rgb;
    if(!strcmp(label,"RUN")||!strcmp(label,"Run")||!strcmp(label,"Exécuter")||!strcmp(label,"Confirmer RUN")||!strcmp(label,"Confirm RUN"))return rgb(24,118,65);
    if(!strncmp(label,"STOP",4)||!strcmp(label,"RESET"))return rgb(159,47,51);
    if(!strcmp(label,"STEP")||!strcmp(label,"OVER")||!strcmp(label,"Déboguer")||!strcmp(label,"Debug")||!strcmp(label,"DEBUG")||!strcmp(label,"Confirmer Debug")||!strcmp(label,"Confirm debug"))return rgb(35,91,157);
    if(!strcmp(label,"Assembler")||!strcmp(label,"Assemble")||!strncmp(label,"BP",2))return rgb(145,99,20);
    return fallback;
}
}
