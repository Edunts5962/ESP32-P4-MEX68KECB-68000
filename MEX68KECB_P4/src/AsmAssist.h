#pragma once
#include <stddef.h>
#include <stdio.h>
// Deliberately small, exact MC68000 register-direct subset.
constexpr unsigned AssistCount = 16;
inline bool assistHasRegister(unsigned op)
{
    return op < AssistCount && op != 4 && op != 5 && op != 6 && op != 15;
}
inline unsigned assistImmediateDigits(unsigned op)
{
    return op == 0 ? 2 : op == 15 ? 1 : 0;
}
inline unsigned assistOpcode(unsigned op, unsigned reg, unsigned imm)
{
    reg &= 7;
    switch (op)
    {
        case 0: return 0x7000 | (reg << 9) | (imm & 255);
        case 1: return 0x5280 | reg;
        case 2: return 0x5380 | reg;
        case 3: return 0x4280 | reg;
        case 4: return 0x4e71;
        case 5: return 0x4e75;
        case 6: return 0x60fe;
        case 7: return 0x4a80 | reg;// TST.L Dn
        case 8: return 0x4480 | reg;// NEG.L Dn
        case 9: return 0x4680 | reg;// NOT.L Dn
        case 10: return 0x4840 | reg;// SWAP Dn
        case 11: return 0x4880 | reg;// EXT.W Dn
        case 12: return 0x48c0 | reg;// EXT.L Dn
        case 13: return 0x5240 | reg;// ADDQ.W #1,Dn
        case 14: return 0x5340 | reg;// SUBQ.W #1,Dn
        default: return 0x4e40 | (imm & 15);// TRAP #n
    }
}
inline void assistMnemonic(unsigned op, unsigned reg, unsigned imm, char *out, size_t size)
{
    switch (op)
    {
        case 0: snprintf(out, size, "MOVEQ #%d,D%u", (imm & 128) ? int(imm & 255) - 256 : int(imm & 255), reg & 7);
        break;
        case 1: snprintf(out, size, "ADDQ.L #1,D%u", reg & 7);
        break;
        case 2: snprintf(out, size, "SUBQ.L #1,D%u", reg & 7);
        break;
        case 3: snprintf(out, size, "CLR.L D%u", reg & 7);
        break;
        case 4: snprintf(out, size, "NOP");
        break;
        case 5: snprintf(out, size, "RTS");
        break;
        case 6: snprintf(out, size, "BRA.S *");
        break;
        case 7: snprintf(out, size, "TST.L D%u", reg & 7);
        break;
        case 8: snprintf(out, size, "NEG.L D%u", reg & 7);
        break;
        case 9: snprintf(out, size, "NOT.L D%u", reg & 7);
        break;
        case 10: snprintf(out, size, "SWAP D%u", reg & 7);
        break;
        case 11: snprintf(out, size, "EXT.W D%u", reg & 7);
        break;
        case 12: snprintf(out, size, "EXT.L D%u", reg & 7);
        break;
        case 13: snprintf(out, size, "ADDQ.W #1,D%u", reg & 7);
        break;
        case 14: snprintf(out, size, "SUBQ.W #1,D%u", reg & 7);
        break;
        default: snprintf(out, size, "TRAP #%u", imm & 15);
        break;
    }
}
