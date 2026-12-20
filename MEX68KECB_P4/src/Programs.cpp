#include "Programs.h"

namespace
{
constexpr uint8_t counter[] = {0x70, 0x00, 0x52, 0x80, 0x11, 0xc0, 0x11, 0x00, 0x60, 0xf8};
constexpr uint8_t loop[] = {0x60, 0xfe};
constexpr uint8_t flags[] = {0x70, 0x7f, 0x52, 0x00, 0x44, 0x00, 0x42, 0x00, 0x60, 0xfe};
constexpr uint8_t call[] = {0x70, 0x00, 0x61, 0x02, 0x60, 0xfe, 0x52, 0x80, 0x4e, 0x75};
constexpr uint8_t rotate[] = {0x70, 0x01, 0xe3, 0x18, 0x11, 0xc0, 0x11, 0x00, 0x60, 0xf8};
constexpr uint8_t parallel[] = {
    0x13, 0xfc, 0x00, 0xff, 0x00, 0x01, 0x00, 0x05, // MOVE.B #$FF,$10005.L
    0x70, 0x01, 0x13, 0xc0, 0x00, 0x01, 0x00, 0x11, // MOVE.B D0,$10011.L
    0xe3, 0x18, 0x60, 0xf6};
constexpr uint8_t addressError[] = {0x30, 0x38, 0x11, 0x01, 0x60, 0xfe};
constexpr uint8_t clock[] = {
    0x20, 0x39, 0x00, 0x04, 0x00, 0x00, // MOVE.L $40000.L,D0
    0x21, 0xc0, 0x11, 0x00,             // MOVE.L D0,$1100.W
    0x60, 0xf4                          // BRA.S start
};
constexpr uint8_t irqDemo[] = {
    0x21, 0xfc, 0x00, 0x00, 0x10, 0xea, 0x00, 0x7c, // MOVE.L #$10EA,$7C.W
    0x60, 0xfe, 0x52, 0x81, 0x4e, 0x73              // ADDQ.L #1,D1 ; RTE
};
constexpr uint8_t carry[] = {0x20, 0x3c, 0x00, 0x00, 0x00, 0xff, 0x52, 0x00, 0x60, 0xfe};
constexpr uint8_t signedCompare[] = {0x70, 0xff, 0x72, 0x01, 0xb0, 0x01,
                                     0x5e, 0xc2, 0x52, 0xc3, 0x60, 0xfe};
constexpr uint8_t asciiHex[] = {
    0x0c, 0x00, 0x00, 0x30, 0x6d, 0x20, 0x0c, 0x00, 0x00, 0x39, 0x6e, 0x08, 0x02, 0x80, 0x00, 0x00,
    0x00, 0x0f, 0x60, 0xfe, 0x0c, 0x00, 0x00, 0x41, 0x6d, 0x0c, 0x0c, 0x00, 0x00, 0x46, 0x6e, 0x06,
    0x04, 0x00, 0x00, 0x07, 0x60, 0xe6, 0x20, 0x3c, 0x00, 0x00, 0x00, 0xff, 0x4e, 0xf8, 0x10, 0x12};
constexpr uint8_t echoJ3[] = {0x08, 0x39, 0x00, 0x00, 0x00, 0x01, 0x00, 0x40, 0x67, 0xf6, 0x13,
                              0xf9, 0x00, 0x01, 0x00, 0x42, 0x00, 0x01, 0x00, 0x42, 0x60, 0xea};
constexpr uint8_t byteWrap[] = {
    0x70, 0xff,             // MOVEQ #-1,D0
    0x52, 0x00,             // ADDQ.B #1,D0
    0x11, 0xc0, 0x15, 0x00, // MOVE.B D0,$1500.W
    0x60, 0xfe              // BRA.S *
};
constexpr uint8_t stopIrq[] = {
    0x70, 0x00,                                     // MOVEQ #0,D0
    0x21, 0xfc, 0x00, 0x00, 0x17, 0x10, 0x00, 0x64, // MOVE.L #$1710,$64.W
    0x4e, 0x72, 0x20, 0x00,                         // STOP #$2000
    0x60, 0xfe,                                     // BRA.S *
    0x52, 0x80, 0x4e, 0x73                          // ADDQ.L #1,D0 ; RTE
};
#include "AcademyBytes.h"
#include "HardwarePrograms.h"
#include "ExtensionPrograms.h"
} // namespace

const Program programs[] = {
    {"Compteur", "Counter", "STEP x3: D0=1, RAM $1100=01. Puis +3 STEP: 02. Code a $1000 fixe.", "STEP x3: D0=1, RAM $1100=01. Then +3 STEP: 02. Code at $1000 fixed.", 0x1000,
     counter, sizeof counter, 0x1100, 1},
    {"Boucle ABORT", "ABORT loop", "RUN puis ABORT niveau 7.", "RUN then level-7 ABORT.", 0x1020,
     loop, sizeof loop},
    {"Drapeaux CCR", "CCR flags", "Observe N, Z, V et C.", "Watch N, Z, V and C.", 0x1040, flags,
     sizeof flags},
    {"Sous-programme", "Subroutine", "Compare STEP et OVER sur BSR.",
     "Compare STEP and OVER on BSR.", 0x1060, call, sizeof call},
    {"Rotation 8 bits", "8-bit rotate", "STEP x2: D0=02, puis STEP: RAM $1100=02.",
     "STEP x2: D0=02, then STEP: RAM $1100=02.", 0x1080, rotate, sizeof rotate, 0x1100, 1},
    {"Port A du PI/T", "PI/T port A", "Configure DDR A et observe PA.", "Set DDR A and observe PA.",
     0x10a0, parallel, sizeof parallel},
    {"Adresse impaire", "Odd address", "Suis le vecteur 3 dans TUTOR.", "Follow vector 3 in TUTOR.",
     0x10c0, addressError, sizeof addressError},
    {"IRQ niveau 7 + RTE", "Level-7 IRQ + RTE", "STEP sur MOVE.L, puis IRQ7.",
     "STEP over MOVE.L, then IRQ7.", 0x10e0, irqDemo, sizeof irqDemo},
    {"Horloge", "Clock", "Copie les secondes E2 dans la RAM.",
     "Copy the E2 seconds counter to RAM.", 0x1120, clock, sizeof clock, 0x1100, 4},
    {"Retenue sur octet", "Byte carry", "D0=$FF puis ADDQ.B. Inspecter X Z C.",
     "D0=$FF then ADDQ.B. Inspect X Z C.", 0x1600, carry, sizeof carry},
    {"Signe ou non signe", "Signed vs unsigned", "$FF et $01 : comparer BGT et BHI.",
     "Compare BGT and BHI for $FF and $01.", 0x1620, signedCompare, sizeof signedCompare},
    {"ASCII vers hexadecimal", "ASCII to hex", "Conversion du manuel. D0 contient le caractere.",
     "Manual conversion. D0 contains the character.", 0x1000, asciiHex, sizeof asciiHex},
    {"Echo du clavier J3", "J3 keyboard echo", "RUN puis taper sur J3. ABORT pour quitter.",
     "RUN and type on J3. ABORT to quit.", 0x1660, echoJ3, sizeof echoJ3},
    {"Zero sur un octet", "Zero in one byte", "Comparer D0, Z et la RAM a $1500.",
     "Compare D0, Z and RAM at $1500.", 0x1680, byteWrap, sizeof byteWrap, 0x1500, 1},
    {"STOP et IRQ1", "STOP and IRQ1", "Observer WAIT IRQ puis le retour RTE.",
     "Watch WAIT IRQ then return with RTE.", 0x1700, stopIrq, sizeof stopIrq},
#include "AcademyPrograms.h"
    {"Miroir PB vers PA", "PB to PA mirror", "RUN, IO : basculer PB; PA suit le CPU.", "RUN, IO: toggle PB; PA follows CPU.", 0x3000, hw_mirror, sizeof hw_mirror},
    {"Timer PI/T", "PI/T timer", "CAPTURE, RUN : TSR bit 0 puis D0=1.", "CAPTURE, RUN: TSR bit 0 then D0=1.", 0x3100, hw_timer, sizeof hw_timer},
    {"Echo ACIA2", "ACIA2 echo", "RUN, Web IO : injecter 41, observer RX/TX.", "RUN, Web IO: inject 41, observe RX/TX.", 0x3200, hw_acia2, sizeof hw_acia2},
    {"RAM E1 / 64 Kio", "E1 RAM / 64 KiB", "STOP, EXTENSIONS: RAM ON. LOAD/RUN: D0=12345678, D1=ABCD.", "STOP, EXTENSIONS: RAM ON. LOAD/RUN: D0=12345678, D1=ABCD.", 0x3300, ext_e1, sizeof ext_e1, 0x20000, 4},
    {"Bus E6 / IRQ4", "E6 bus / IRQ4", "STOP, EXTENSIONS: E6 ON. LOAD/RUN, basculer IN. OUT=IN; D1 compte les IRQ.", "STOP, EXTENSIONS: E6 ON. LOAD/RUN, toggle IN. OUT=IN; D1 counts IRQs.", 0x3400, ext_e6, sizeof ext_e6},
};

const size_t programCount = sizeof programs / sizeof programs[0];
unsigned catalogProgramIndex(unsigned slot)
{
    return slot < classicProgramCount ? slot : unsigned(programCount) - hardwareProgramCount + slot - classicProgramCount;
}
