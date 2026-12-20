#pragma once
#include <Arduino.h>
#include "TouchMath.h"
namespace Touch {
    struct Sample {
        bool down=false;
        bool cancel=false;
        TouchMath::Point raw={
            0,0
        }, second={
            0,0
        };
        uint8_t count=0;
    };
    bool begin();
    bool ready();
    Sample poll();
    uint8_t address();
    uint32_t errors();
}
