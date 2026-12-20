#pragma once
#include <Arduino.h>
#include "ff.h"
namespace SafeSD {
    struct Entry {
        char name[256];
        uint64_t bytes;
        bool directory=false;
    };
    extern bool mounted;
    extern uint64_t capacity;
    extern uint32_t rejected;
    extern char message[96];
    bool recoverSource28(const char* path,const char* data,size_t n);
    bool saveNewSource(const char* path,const char* data,size_t n);
    bool readChunk143(const char*,uint64_t,size_t,uint8_t*,size_t,size_t&);
    bool recoverCopy28(const char*,const char*,uint64_t,uint8_t*);
    bool copy143(const char*,const char*,uint64_t,uint8_t*);
    bool mkdir26(const char* parent,const char* name);
    bool rename143(const char*,const char*,uint64_t);
    bool delete143(const char*,const char*,uint64_t);
    bool space24(uint64_t& freeBytes);
    uint32_t captureEpoch59();
    bool captureWriteLocked59();
    const char* captureError59();
    bool captureList59(const char* path,Entry* entries,unsigned limit,unsigned skip,unsigned& count,bool& complete);
    bool captureStart59(char* session, size_t cap);
    bool captureCheckSession59(const char* session);
    bool captureSave59(const char* path, const uint8_t* data, size_t n);
    bool captureDelete59(const char* path, uint64_t expected);
    bool captureInfo59(const char* path, uint64_t& size);
    bool readProbe24(uint8_t* scratch, size_t capacity, unsigned& bytes);
    bool mount();
    void unmount();
    bool lockForNetwork();
    void networkStarted();
    bool openRead(FIL&,const char*);
    bool readExact(const char*,uint8_t*,size_t);
    bool readText(const char*,char*,size_t,size_t&);
    unsigned list(const char*,Entry*,unsigned,unsigned,bool directories=false,bool* complete=nullptr);
}
