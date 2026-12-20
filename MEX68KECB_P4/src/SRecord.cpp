#include "SRecord.h"
#include <string.h>
namespace
{
    constexpr unsigned LoadBase = 0x900;

    int hexDigit(char c)
    {
        if (c >= '0' && c <= '9')
        return c - '0';
        if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
        if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
        return -1;
    }
}// namespace

bool parseSRecord(const char *text, uint8_t *ram, uint8_t *seen, size_t capacity,
SRecordImage &image, const char *&error, uint32_t manualEntry)
{
    unsigned first = 0x8000, last = 0, entry = 0;
    bool terminated = false, headerSeen = false, countSeen = false;
    unsigned dataRecords = 0;
    if (!text || !ram || !seen || !capacity)
    {
        error = "Buffer";
        return false;
    }
    if (capacity > 0x8000 - LoadBase)
    {
        error = "Buffer";
        return false;
    }
    memset(seen, 0, (capacity + 7) / 8);
    for (const char *cursor = text; *cursor;)
    {
        while (*cursor == '\r' || *cursor == '\n' || *cursor == ' ' || *cursor == '\t')
        {
            ++cursor;
        }
        if (!*cursor)
        break;

        const char *end = cursor;
        while (*end && *end != '\r' && *end != '\n')
        ++end;
        if (terminated || end - cursor < 10 || *cursor != 'S' || ((end - cursor) & 1))
        {
            error = "Record syntax";
            return false;
        }

        char kind = cursor[1];
        const unsigned length = (end - cursor - 2) / 2;
        uint8_t bytes[256];
        if (length > sizeof(bytes))
        {
            error = "Record too long";
            return false;
        }

        unsigned checksum = 0;
        for (unsigned i = 0; i < length; ++i)
        {
            int high = hexDigit(cursor[2 + 2 * i]);
            int low = hexDigit(cursor[3 + 2 * i]);
            if (high < 0 || low < 0)
            {
                error = "Hex digits";
                return false;
            }
            bytes[i] = static_cast<uint8_t>((high << 4) | low);
            checksum += bytes[i];
        }
        cursor = end;
        if (bytes[0] + 1u != length || (checksum & 255) != 255)
        {
            error = "Record length/checksum";
            return false;
        }

        unsigned width = kind == '2' || kind == '6' || kind == '8' ? 3
        : kind == '3' || kind == '7'              ? 4
        : 2;
        if (length < width + 2)
        {
            error = "Truncated address";
            return false;
        }
        unsigned address = 0;
        for (unsigned i = 1; i <= width; ++i)
        address = (address << 8) | bytes[i];
        unsigned count = length - width - 2;
        if (kind == '0')
        {
            if (headerSeen || dataRecords || countSeen)
            {
                error = "Unexpected header";
                return false;
            }
            headerSeen = true;
            continue;
        }
        if (kind == '5' || kind == '6')
        {
            if (count || countSeen || address != dataRecords)
            {
                error = "Invalid data record count";
                return false;
            }
            countSeen = true;
            continue;
        }
        if (kind == '7' || kind == '8' || kind == '9')
        {
            if (count)
            {
                error = "Invalid termination";
                return false;
            }
            terminated = true;
            entry = address;
            continue;
        }
        if (countSeen || (kind < '1' || kind > '3') || address < LoadBase || address >= 0x8000 ||
        count > 0x8000 - address || address - LoadBase + count > capacity)
        {
            error = "Data outside user RAM";
            return false;
        }
        ++dataRecords;
        for (unsigned i = 0; i < count; ++i)
        {
            unsigned offset = address - LoadBase + i;
            uint8_t bit = 1u << (offset & 7);
            if (seen[offset >> 3] & bit)
            {
                error = "Overlapping data";
                return false;
            }
            seen[offset >> 3] |= bit;
            ram[offset] = bytes[width + 1 + i];
        }
        if (count && address < first)
        first = address;
        if (count && address + count > last)
        last = address + count;
    }
    if (!terminated && manualEntry != UINT32_MAX)
    {
        entry = manualEntry;
        terminated = true;
    }
    if (!terminated || entry < first || (entry & 1) || entry >= last || last - entry < 2)
    {
        error = "Missing or invalid entry point";
        return false;
    }
    for (unsigned address = entry; address < entry + 2; ++address)
    {
        unsigned offset = address - LoadBase;
        if (!(seen[offset >> 3] & (1u << (offset & 7))))
        {
            error = "Entry in gap";
            return false;
        }
    }
    image = {
        static_cast<uint16_t>(first), static_cast<uint16_t>(entry), last - first
    };
    error = nullptr;
    return true;
}
