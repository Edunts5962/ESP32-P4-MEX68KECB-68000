#pragma once
#include <stddef.h>
#include <stdint.h>
struct SRecordImage
{
    uint16_t start;
    uint16_t entry;
    size_t size;
};

bool parseSRecord(const char *text, uint8_t *ram, uint8_t *seen, size_t capacity,
SRecordImage &image, const char *&error, uint32_t manualEntry = UINT32_MAX);
