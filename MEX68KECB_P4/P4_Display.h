#pragma once
#include <Arduino.h>
namespace Display {
    bool begin();
    uint16_t *canvas();
    bool ready();
    // Poll scanout completion without waiting; false means retry in a later loop.
    bool service();
    uint32_t partialFrames();
    uint32_t lastRotatedPixels();
    uint32_t deferredPolls();
    int brightness();
    bool setBrightness(int percent);
    bool ppaAvailable();
    bool doubleBuffered();
    uint32_t acceleratedFrames();
    uint32_t softwareFrames();
    uint32_t synchronizationFailures();
    // Latched first fatal fault; no further submission until hardware reset.
    const char* faultReason();
    uint32_t ppaFailures();
    uint32_t backlightFailures();
    uint32_t dmaCompletions();
    // Compare PPA output with software using a non-symmetric full-frame pattern.
    bool qualifyPpa(uint32_t &softwareUs, uint32_t &hardwareUs);
    uint32_t skippedFrames();
    uint32_t scanEvents();
    const char* scanEventSource();
    // Returns false also for an identical frame (no DMA transfer needed).
    bool present(bool usePpa, uint32_t &rotationUs, uint32_t &transferUs, bool deduplicate=true);
}
