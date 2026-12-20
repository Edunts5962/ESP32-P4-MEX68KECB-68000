#pragma once
#include <stdint.h>
#include <stdio.h>
#include "AsmAssist.h"
// A bounded visual source editor. Labels retain their identity when rows move.
class AsmProject
{
    public:
    static constexpr unsigned Capacity = 128;
    static constexpr unsigned OperationCount = 40;
    struct Line {
        unsigned id = 0, op = 0, reg = 0, value = 0, target = 0;
    };
    struct Image {
        uint8_t bytes[Capacity * 4]{
        };
        unsigned size = 0;
        unsigned errorLine = 0;
    };
    unsigned count() const {
        return count_;
    }
    unsigned origin() const {
        return origin_;
    }
    bool setOrigin(unsigned address)
    {
        if (address < 0x900 || address > 0x7ffe || (address & 1)) return false;
        origin_ = address;
        return true;
    }
    const char *assemble(Image &image) const {
        return assemble(origin_, image);
    }
    const Line &line(unsigned i) const {
        return lines_[i];
    }
    static bool branch(unsigned op) {
        return op >= AssistCount && op < 32;
    }
    static bool extended(unsigned op) {
        return op >= 32 && op < OperationCount;
    }
    static unsigned width(unsigned op) {
        return branch(op) || extended(op) ? 4 : 2;
    }
    static unsigned immediateDigits(unsigned op) {
        return extended(op) ? 4 : assistImmediateDigits(op);
    }
    static bool hasRegister(unsigned op) {
        return extended(op) || assistHasRegister(op);
    }
    static bool addressRegister(unsigned op) {
        return op == 39;
    }
    static const char *name(unsigned op)
    {
        static const char *const names[] = {
            "MOVEQ", "ADDQ.L", "SUBQ.L", "CLR.L", "NOP", "RTS", "BRA.S", "TST.L",
            "NEG.L", "NOT.L", "SWAP", "EXT.W", "EXT.L", "ADDQ.W", "SUBQ.W", "TRAP",
            "BRA.W", "BSR.W", "BNE.W", "BEQ.W", "BHI.W", "BLS.W", "BCC.W", "BCS.W", "BVC.W", "BVS.W", "BPL.W", "BMI.W", "BGE.W", "BLT.W", "BGT.W", "BLE.W",
            "MOVE.W", "ADDI.W", "SUBI.W", "CMPI.W", "ANDI.W", "ORI.W", "EORI.W", "MOVEA.W"
        };
        return op < OperationCount ? names[op] : "?";
    }
    static unsigned opcode(const Line &item)
    {
        if (extended(item.op))
        {
            static const unsigned words[] = {
                0x303c, 0x0640, 0x0440, 0x0c40, 0x0240, 0x0040, 0x0a40, 0x307c
            };
            return words[item.op - 32] | ((item.op == 32 || item.op == 39) ? (item.reg << 9) : item.reg);
        }
        return assistOpcode(item.op, item.reg, item.value);
    }
    unsigned address(unsigned origin, unsigned index) const
    {
        for (unsigned i = 0; i < index && i < count_; ++i) origin += width(lines_[i].op);
        return origin;
    }
    int find(unsigned id) const
    {
        for (unsigned i = 0; i < count_; ++i) if (lines_[i].id == id) return int(i);
        return -1;
    }
    bool insert(unsigned index, Line item)
    {
        if (index > count_ || count_ == Capacity || nextId_ > 999 || !valid(item)) return false;
        for (unsigned i = count_; i > index; --i) lines_[i] = lines_[i - 1];
        item.id = nextId_++;
        lines_[index] = item;
        ++count_;
        return true;
    }
    bool replace(unsigned index, Line item)
    {
        if (index >= count_ || !valid(item)) return false;
        item.id = lines_[index].id;
        lines_[index] = item;
        return true;
    }
    bool erase(unsigned index)
    {
        if (index >= count_) return false;
        for (unsigned i = index; i + 1 < count_; ++i) lines_[i] = lines_[i + 1];
        --count_;
        return true;
    }
    void clear() {
        count_ = 0;
        nextId_ = 1;
    }
    // Restore a complete draft only after validating identities and operands.
    bool restore(unsigned origin, const Line *items, unsigned count)
    {
        if (!items || !count || count > Capacity || origin < 0x900 || origin > 0x7ffe || (origin & 1)) return false;
        unsigned largest = 0;
        for (unsigned i = 0; i < count; ++i)
        {
            const Line &item = items[i];
            if (!item.id || item.id > 999 || !valid(item) || item.target > 999) return false;
            for (unsigned j = 0; j < i; ++j)
            if (items[j].id == item.id) return false;
            if (item.id > largest) largest = item.id;
        }
        for (unsigned i = 0; i < count; ++i) lines_[i] = items[i];
        count_ = count;
        origin_ = origin;
        nextId_ = largest + 1;
        return true;
    }
    static void mnemonic(const Line &item, char *out, size_t size)
    {
        if (branch(item.op))
        {
            snprintf(out, size, "%s L%03u", name(item.op), item.target);
        }
        else if (extended(item.op))
        snprintf(out, size, "%s #$%04X,%c%u", name(item.op), item.value, addressRegister(item.op) ? 'A' : 'D', item.reg);
        else assistMnemonic(item.op, item.reg, item.value, out, size);
    }
    // Validation and code generation occur entirely in a temporary buffer.
    const char *assemble(unsigned origin, Image &image) const
    {
        image = Image{
        };
        if (!count_) return "Empty project";
        if (origin < 0x900 || origin > 0x7ffe || (origin & 1)) return "Even user RAM origin required";
        if (address(origin, count_) > 0x8000) return "Program exceeds user RAM";
        for (unsigned i = 0; i < count_; ++i)
        {
            const Line &item = lines_[i];
            image.errorLine = i + 1;
            if (!valid(item)) return "Invalid instruction";
            unsigned word;
            if (branch(item.op))
            {
                int target = find(item.target);
                if (target < 0) return "Missing branch label";
                static const unsigned words[] = {
                    0x6000, 0x6100, 0x6600, 0x6700, 0x6200, 0x6300, 0x6400, 0x6500, 0x6800, 0x6900, 0x6a00, 0x6b00, 0x6c00, 0x6d00, 0x6e00, 0x6f00
                };
                word = words[item.op - AssistCount];
                emit(image, word);
                // 68000 word branch displacement is relative to opcode address + 2.
                const int32_t displacement = int32_t(address(origin, unsigned(target))) -
                int32_t(address(origin, i) + 2);
                emit(image, uint16_t(displacement));
            }
            else
            {
                emit(image, opcode(item));
                if (extended(item.op)) emit(image, item.value);
            }
        }
        image.errorLine = 0;
        return nullptr;
    }
    private:
    static bool valid(const Line &item)
    {
        return item.op < OperationCount && item.reg < 8 && item.value <= (extended(item.op) ? 65535u : 255u) &&
        (item.op != 15 || item.value <= 15);
    }
    static void emit(Image &image, unsigned word)
    {
        image.bytes[image.size++] = uint8_t(word >> 8);
        image.bytes[image.size++] = uint8_t(word);
    }
    Line lines_[Capacity]{
    };
    unsigned count_ = 0, nextId_ = 1, origin_ = 0x1400;
};
