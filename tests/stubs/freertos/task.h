#pragma once
#include "FreeRTOS.h"
inline bool hostTaskFail139=false;
inline int hostTaskTarget139=-1;
inline int xTaskCreatePinnedToCore(void(*)(void*),const char*,unsigned,void*,int,void*,int core){hostTaskTarget139=core;return hostTaskFail139?0:pdPASS;}
inline void vTaskDelay(unsigned){}
inline int xPortGetCoreID(){return 1;}
inline unsigned uxTaskGetStackHighWaterMark(void*){return 4096;}
