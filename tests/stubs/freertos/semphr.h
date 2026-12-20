#pragma once
#include <mutex>
#include "FreeRTOS.h"
using SemaphoreHandle_t=std::mutex*;
inline bool hostMutexFail139=false;
inline SemaphoreHandle_t xSemaphoreCreateMutex(){return hostMutexFail139?nullptr:new std::mutex;}
inline void vSemaphoreDelete(SemaphoreHandle_t m){delete m;}
inline int xSemaphoreTake(SemaphoreHandle_t m,unsigned timeout){if(timeout==0)return m->try_lock()?pdPASS:0;m->lock();return pdPASS;}
inline void xSemaphoreGive(SemaphoreHandle_t m){m->unlock();}
