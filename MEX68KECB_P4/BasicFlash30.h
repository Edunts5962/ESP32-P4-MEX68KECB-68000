#pragma once
#include <cstring>
#include <cstddef>
#include "BasicStudio8.h"
#ifdef ARDUINO_ARCH_ESP32
#include <nvs.h>
#endif
// A single explicitly saved BASIC draft. Never erase the namespace or partition.
// The previous FFat record remains separate, readable and untouched.
namespace BasicFlash30 {
    enum class Result {
        Missing, Ok, Error };
    inline bool valid(const char* data, size_t n) {
        if (!n || n > Basic8::Capacity || data[n-1] != 0 || memchr(data, 0, n-1)) return false;
        char normalized[Basic8::Capacity];
        return Basic8::normalize(data, normalized) && !strcmp(data, normalized);
    }
    class Store {
        public:
        // Conservative preflight: leave a page worth of NVS entries for shared settings.
        // Entry counts are an estimate, not a guarantee of contiguous allocation.
        size_t freeEntries=0, requiredEntries=0;
        bool capacityRefused=false;
        Result load(char* out, size_t& n) {
            n = 0;
#ifdef ARDUINO_ARCH_ESP32
            nvs_handle_t handle;
            esp_err_t err = nvs_open("mexbasic30", NVS_READONLY, &handle);
            if (err == ESP_ERR_NVS_NOT_FOUND) return Result::Missing;
            if (err != ESP_OK) return Result::Error;
            size_t length = Basic8::Capacity;
            err = nvs_get_blob(handle, "draft", out, &length);
            nvs_close(handle);
            if (err == ESP_ERR_NVS_NOT_FOUND) return Result::Missing;
            if (err != ESP_OK || !valid(out, length)) return Result::Error;
            n = length;
#else
            if (!size) return Result::Missing;
            if (!valid(data, size)) return Result::Error;
            n = size;
            memcpy(out, data, n);
#endif
            return Result::Ok;
        }
        bool save(const char* source, bool& attempted, bool& unchanged) {
            attempted = unchanged = false;
            freeEntries=requiredEntries=0;
            capacityRefused=false;
            const size_t n = strlen(source) + 1;
            if (!valid(source, n)) return false;
            char previous[Basic8::Capacity];
            size_t length = 0;
            const Result status = load(previous, length);
            if (status == Result::Error) return false;
            if (status == Result::Ok && n == length && !memcmp(previous, source, n)) {
                unchanged = true;
                return true;
            }
#ifdef ARDUINO_ARCH_ESP32
            nvs_stats_t stats{
            };
            requiredEntries=(n+31u)/32u+8u+126u;
            if(nvs_get_stats(nullptr,&stats)!=ESP_OK) {
                capacityRefused=true;
                return false;
            }
            freeEntries=stats.free_entries;
            if(freeEntries<requiredEntries) {
                capacityRefused=true;
                return false;
            }
#endif
            attempted = true;
#ifdef ARDUINO_ARCH_ESP32
            nvs_handle_t handle;
            if (nvs_open("mexbasic30", NVS_READWRITE, &handle) != ESP_OK) return false;
            memcpy(previous, source, n);
            const esp_err_t written = nvs_set_blob(handle, "draft", previous, n);
            const esp_err_t committed = written == ESP_OK ? nvs_commit(handle) : written;
            nvs_close(handle);
            if (committed != ESP_OK) return false;
#else
            memcpy(data, source, n);
            size = n;
#endif
            return load(previous, length) == Result::Ok && length == n && !memcmp(previous, source, n);
        }
        private:
#ifndef ARDUINO_ARCH_ESP32
        char data[Basic8::Capacity]{
        };
        size_t size = 0;
#endif
    };
}
