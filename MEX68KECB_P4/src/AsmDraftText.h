#pragma once
#include "AsmProject.h"
#include <string.h>
#include <ctype.h>
#include <memory>
#include <new>
// Imports the exact, portable source emitted by the tactile editor. Other
// assembler dialects remain readable as text and editable on the web.
inline bool asmDraftText(const char *source, AsmProject &project)
{
    if (!source) return false;
    std::unique_ptr<AsmProject::Line[]> items(new (std::nothrow) AsmProject::Line[AsmProject::Capacity]{});
    if (!items) return false;
    unsigned count = 0, origin = 0, pending = 0;
    bool haveOrigin = false;
    while (*source)
    {
        char line[96];
        unsigned length = 0;
        while (*source && *source != '\n')
        {
            if (length + 1 >= sizeof line) return false;
            line[length++] = *source++;
        }
        if (*source == '\n') ++source;
        line[length] = 0;
        while (length && isspace(static_cast<unsigned char>(line[length - 1]))) line[--length] = 0;
        const char *text = line;
        while (isspace(static_cast<unsigned char>(*text))) ++text;
        if (!*text) continue;
        int consumed = 0;
        unsigned number = 0;
        if (!haveOrigin)
        {
            if (sscanf(text, "ORG $%4x%n", &origin, &consumed) != 1 || text[consumed]) return false;
            haveOrigin = true;
            continue;
        }
        if (!pending)
        {
            if (sscanf(text, "L%3u:%n", &number, &consumed) != 1 || !consumed || text[consumed] || !number || number > 999) return false;
            pending = number;
            continue;
        }
        if (count == AsmProject::Capacity) return false;
        AsmProject::Line item{
            pending, 0, 0, 0, 0
        };
        bool match = false;
        char canonical[48];
        for (unsigned op = 0; op < AsmProject::OperationCount && !match; ++op)
        {
            item.op = op;
            item.reg = item.value = item.target = 0;
            if (AsmProject::branch(op))
            {
                const char *target = strchr(text, ' ');
                if (!target || sscanf(target, " L%3u%n", &number, &consumed) != 1 || number > 999) continue;
                item.target = number;
                AsmProject::mnemonic(item, canonical, sizeof canonical);
                match = !strcmp(text, canonical);
            }
            else if (AsmProject::extended(op))
            {
                unsigned reg;
                const char *operand = strchr(text, ' ');
                char kind;
                if (!operand || sscanf(operand, " #$%4x,%c%1u", &number, &kind, &reg) != 3 || reg > 7 || number > 65535) continue;
                item.reg = reg;
                item.value = number;
                AsmProject::mnemonic(item, canonical, sizeof canonical);
                match = !strcmp(text, canonical);
            }
            else if (op == 0)
            {
                int immediate;
                unsigned reg;
                if (sscanf(text, "MOVEQ #%4d,D%1u", &immediate, &reg) != 2 || immediate < -128 || immediate > 127 || reg > 7) continue;
                item.reg = reg;
                item.value = static_cast<unsigned>(immediate) & 255;
                AsmProject::mnemonic(item, canonical, sizeof canonical);
                match = !strcmp(text, canonical);
            }
            else if (op == 15)
            {
                if (sscanf(text, "TRAP #%2u", &number) != 1 || number > 15) continue;
                item.value = number;
                AsmProject::mnemonic(item, canonical, sizeof canonical);
                match = !strcmp(text, canonical);
            }
            else
            {
                for (unsigned reg = 0; reg < (assistHasRegister(op) ? 8u : 1u) && !match; ++reg)
                {
                    item.reg = reg;
                    AsmProject::mnemonic(item, canonical, sizeof canonical);
                    match = !strcmp(text, canonical);
                }
            }
        }
        if (!match) return false;
        items[count++] = item;
        pending = 0;
    }
    return haveOrigin && !pending && project.restore(origin, items.get(), count);
}
