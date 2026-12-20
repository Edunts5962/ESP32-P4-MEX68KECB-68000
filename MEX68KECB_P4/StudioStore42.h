#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stddef.h>
#include <esp_heap_caps.h>
#include <Arduino.h>
#ifdef ARDUINO_ARCH_ESP32
#include <FFat.h>
#else
#include <map>
#include <string>
#include <vector>
#endif
// Internal flash only. Two independently checksummed generations per record.
// Never formats on mount failure. Explicit initialization requires confirmation.
class StudioStore42 {
    public:
    static constexpr unsigned Slots = 8, Max = 8400;
    struct Record {
        uint32_t magic, generation, size, crc;
        uint8_t bytes[Max];
    };
    struct SaveReport {
        bool unchanged = false, attempted = false, verified = false;
        uint32_t lookupUs = 0, openUs = 0, writeUs = 0, flushUs = 0;
        uint32_t closeUs = 0, verifyUs = 0;
        size_t requested = 0, written = 0;
    };
    SaveReport lastSave;
    bool mounted = false;
    static uint32_t checksum(const void* ptr, size_t n) {
        const uint8_t* p = static_cast<const uint8_t*>(ptr);
        uint32_t h = 2166136261u;
        while (n--) {
            h ^= *p++;
            h *= 16777619u;
        }
        return h;
    }
    bool begin() {
#ifdef ARDUINO_ARCH_ESP32
        mounted = FFat.begin(false, "/ffat", 5, "ffat");
#else
        mounted = true;
#endif
        return mounted;
    }
    bool initializeConfirmed() {
        if (mounted) return false;
#ifdef ARDUINO_ARCH_ESP32
        if (!FFat.format(false, "ffat")) return false;
#endif
        return begin();
    }
    bool load(unsigned key, void* dst, size_t cap, size_t& n) {
        n = 0;
        if (!mounted || !allocate()) return false;
        Record* r = latest(key);
        if (!r || r->size > cap) return false;
        n = r->size;
        if (n) memcpy(dst, r->bytes, n);
        return true;
    }
    bool save(unsigned key, const void* src, size_t n) {
        lastSave = SaveReport{
        };
        if (!mounted || n > Max || !allocate() || (n && !src)) return false;
        uint32_t t = clockUs();
        Record* old = latest(key);
        lastSave.lookupUs = clockUs() - t;
        if (old && old->size == n && (!n || !memcmp(src, old->bytes, n))) {
            lastSave.unchanged = true;
            lastSave.verified = true;
            return true;
        }
        const unsigned side = old == a ? 1 : 0;
        Record* r = side ? b : a;
        const uint32_t generation = old ? old->generation + 1 : 1;
        r->magic = Magic;
        r->generation = generation;
        r->size = n;
        if (n) memcpy(r->bytes, src, n);
        r->crc = digest(*r);
        lastSave.requested = 16 + n;
        if (!write(key, side, r, lastSave.requested)) return false;
        // Read back into the other scratch buffer and compare all stored bytes.
        Record* check = side ? a : b;
        t = clockUs();
        lastSave.verified = read(key, side, check) &&
        check->generation == generation && check->size == n &&
        check->crc == r->crc && (!n || !memcmp(check->bytes, r->bytes, n));
        lastSave.verifyUs = clockUs() - t;
        return lastSave.verified;
    }
#ifndef ARDUINO_ARCH_ESP32
    // In-memory host backend; no claim of physical FAT/flash validation.
    std::map<std::string,std::vector<uint8_t>> files;
#endif
    private:
    static uint32_t clockUs() {
#ifdef ARDUINO_ARCH_ESP32
        return micros();
#else
        return 0;// Host store is a functional mock, not a timing model.
#endif
    }
    static constexpr uint32_t Magic = 0x4d343202u;
    Record *a = nullptr, *b = nullptr;
    bool allocate() {
        if (!a) a = static_cast<Record*>(heap_caps_malloc(sizeof(Record), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
        if (!b) b = static_cast<Record*>(heap_caps_malloc(sizeof(Record), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
        return a && b;
    }
    static uint32_t digest(const Record& r) {
        return checksum(r.bytes, r.size) ^ r.generation ^ (r.size*16777619u) ^ Magic;
    }
    static void path(unsigned key, unsigned side, char* out) {
        snprintf(out, 32, "/mex42_%02u_%u.bin", key, side);
    }
    bool read(unsigned key, unsigned side, Record* r) {
        char p[32];
        path(key, side, p);
        size_t n=0;
#ifdef ARDUINO_ARCH_ESP32
        File f=FFat.open(p, FILE_READ);
        if (!f || f.size()<16 || f.size()>sizeof(Record)) return false;
        n=f.size();
        if (f.read(reinterpret_cast<uint8_t*>(r),n)!=n) return false;
#else
        auto it=files.find(p);
        if(it==files.end()||it->second.size()<16||it->second.size()>sizeof(Record))return false;
        n=it->second.size();
        memcpy(r,it->second.data(),n);
#endif
        return r->magic==Magic && r->size<=Max && n==16+r->size && r->crc==digest(*r);
    }
    bool write(unsigned key, unsigned side, const Record* r, size_t n) {
        char p[32];
        path(key,side,p);
#ifdef ARDUINO_ARCH_ESP32
        // The source is in PSRAM. Use an internal-RAM snapshot for the
        // write call; allocation failure leaves both generations intact.
        auto* staging = static_cast<uint8_t*>(heap_caps_malloc(n, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
        if (!staging) return false;
        memcpy(staging, r, n);
        lastSave.attempted = true;
        uint32_t t = clockUs();
        File f = FFat.open(p, FILE_WRITE);
        lastSave.openUs = clockUs() - t;
        if (!f) {
            heap_caps_free(staging);
            return false;
        }
        t = clockUs();
        lastSave.written = f.write(staging, n);
        lastSave.writeUs = clockUs() - t;
        t = clockUs();
        f.flush();
        lastSave.flushUs = clockUs() - t;
        t = clockUs();
        f.close();
        lastSave.closeUs = clockUs() - t;
        heap_caps_free(staging);
        return lastSave.written == n;
#else
        lastSave.attempted = true;
        auto data = reinterpret_cast<const uint8_t*>(r);
        files[p] = std::vector<uint8_t>(data, data + n);
        lastSave.written = n;
        return true;
#endif
    }
    Record* latest(unsigned key) {
        const bool va=read(key,0,a), vb=read(key,1,b);
        if (!va) return vb?b:nullptr;
        if (!vb) return a;
        return int32_t(b->generation-a->generation)>0?b:a;
    }
};
