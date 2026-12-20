#pragma once
#include <stdint.h>
#include "P4_CpuBudget.h"
// A/B: default to the style dedicated CPU task on ESP32 only.
#ifndef MEX_CPU_DUAL_CORE
#if defined(ARDUINO_ARCH_ESP32)
#define MEX_CPU_DUAL_CORE 1
#else
#define MEX_CPU_DUAL_CORE 0
#endif
#endif
#if MEX_CPU_DUAL_CORE
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#endif
namespace CpuTask139 {
    // No catch-up burst after a blocked UI transaction. A 2 ms budget is
    // deliberately shorter than the previous 10 ms maximum in the UI loop.
    constexpr unsigned budget(uint32_t elapsedUs) {
        return mexP4CycleBudget(elapsedUs > 2000u ? 2000u : elapsedUs);
    }
    class Controller {
#if MEX_CPU_DUAL_CORE
        SemaphoreHandle_t mutex_ = nullptr;
#endif
        bool enabled_ = false;
        const char* status_ = "NOT_STARTED";
        int uiCore_ = -1, targetCore_ = -1;
        public:
        bool active() const {
            return enabled_;
        }
        const char* status() const {
            return status_;
        }
        int uiCore() const {
            return uiCore_;
        }
        int targetCore() const {
            return targetCore_;
        }
        bool start(void (*entry)(void*), int uiCore) {
            if (enabled_) return true;// Keep original affinity metadata.
            uiCore_ = uiCore;
            targetCore_ = -1;
#if MEX_CPU_DUAL_CORE
            if (uiCore != 0 && uiCore != 1) {
                status_ = "INVALID_CORE";
                return false;
            }
            targetCore_ = 1 - uiCore;
            mutex_ = xSemaphoreCreateMutex();
            if (!mutex_) {
                status_ = "MUTEX_FAILURE";
                return false;
            }
            // A newly created task may run immediately on the other core.
            enabled_ = true;
            status_ = "RUNNING";
            if (xTaskCreatePinnedToCore(entry, "M68K core", 8192, nullptr, 1, nullptr, targetCore_) != pdPASS) {
                enabled_ = false;
                status_ = "TASK_FAILURE";
                vSemaphoreDelete(mutex_);
                mutex_ = nullptr;
                return false;
            }
            return true;
#else
            (void)entry;
            status_ = "DISABLED";
            return false;
#endif
        }
        void lock() {
#if MEX_CPU_DUAL_CORE
            if (mutex_) xSemaphoreTake(mutex_, portMAX_DELAY);
#endif
        }
        bool tryLock() {
#if MEX_CPU_DUAL_CORE
            return mutex_ && xSemaphoreTake(mutex_, 0) == pdPASS;
#else
            return false;
#endif
        }
        void unlock() {
#if MEX_CPU_DUAL_CORE
            if (mutex_) xSemaphoreGive(mutex_);
#endif
        }
        Controller() = default;
        Controller(const Controller&) = delete;
        Controller& operator=(const Controller&) = delete;
    };
    // All application-side Machine access remains a single transaction. Only
    // explicitly audited non-Machine sections may temporarily release the lock.
    struct Guard {
        Controller& cpu;
        explicit Guard(Controller& c) : cpu(c) {
            cpu.lock();
        }
        ~Guard() {
            cpu.unlock();
        }
        Guard(const Guard&) = delete;
        Guard& operator=(const Guard&) = delete;
    };
    struct Window {
        Controller& cpu;
        explicit Window(Controller& c) : cpu(c) {
            cpu.unlock();
        }
        ~Window() {
            cpu.lock();
        }
        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;
    };
}
