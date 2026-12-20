#include <Arduino.h>

#if defined(SET_LOOP_TASK_STACK_SIZE)
SET_LOOP_TASK_STACK_SIZE(24 * 1024);
#endif

void mexP4Setup();
void mexP4Loop();

void setup() {
    mexP4Setup();
}

void loop() {
    mexP4Loop();
}
