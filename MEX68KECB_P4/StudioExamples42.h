#pragma once
// Real executable MC68000 examples, separate from the eight personal slots.
struct StudioExample42 {
    const char* name;
    const char* source;
    const char* fr;
    const char* en;
};
static constexpr StudioExample42 studioExamples42[] = {
    {
        "01_Compteur.asm", "ORG $1400\nMOVEQ #3,D0\nADDQ.L #2,D0\nFIN: BRA.S FIN\n", "D0 = 5 apres 2 STEP", "D0 = 5 after 2 STEP"
    },
    {
        "02_Decompteur.asm", "ORG $1400\nMOVEQ #3,D0\nMOVEQ #2,D1\nBOUCLE: SUBQ.L #1,D0\nDBRA D1,BOUCLE\nFIN: BRA.S FIN\n", "D0 = 0, D1 bas = FFFF", "D0 = 0, low D1 = FFFF"
    },
    {
        "03_Calcul.asm", "ORG $1400\nMOVEQ #6,D0\nADDQ.L #2,D0\nSUBQ.L #1,D0\nMULU #3,D0\nDIVU #7,D0\nFIN: BRA.S FIN\n", "D0 = 3 apres 5 STEP", "D0 = 3 after 5 STEP"
    },
    {
        "04_Copie.asm", "ORG $1400\nLEA TABLE(PC),A0\nLEA $1500,A1\nMOVE.W (A0)+,(A1)+\nMOVE.W (A0)+,(A1)+\nFIN: BRA.S FIN\nTABLE: DC.W $1234,$5678\n", "RAM $1500 = 12 34 56 78", "RAM $1500 = 12 34 56 78"
    },
    {
        "05_Tableau.asm", "ORG $1400\nLEA TABLE(PC),A0\nMOVEQ #0,D0\nMOVE.W (A0)+,D0\nADD.W (A0),D0\nFIN: BRA.S FIN\nTABLE: DC.W 10,20\n", "D0 = 30 apres 4 STEP", "D0 = 30 after 4 STEP"
    },
    {
        "06_Conditions.asm", "ORG $1400\nMOVEQ #7,D0\nCMPI.L #7,D0\nBEQ.S EGAL\nMOVEQ #0,D1\nBRA.S FIN\nEGAL: MOVEQ #1,D1\nFIN: BRA.S FIN\n", "D1 = 1 si egalite", "D1 = 1 when equal"
    },
    {
        "07_SousProgramme.asm", "ORG $1400\nLEA $7F00,A7\nMOVEQ #4,D0\nBSR.S DOUBLE\nFIN: BRA.S FIN\nDOUBLE: ADD.L D0,D0\nRTS\n", "D0 = 8, retour et A7 restaure", "D0 = 8, return and A7 restored"
    },
    {
        "08_Pile.asm", "ORG $1400\nLEA $7F00,A7\nMOVEQ #42,D0\nMOVE.L D0,-(A7)\nCLR.L D0\nMOVE.L (A7)+,D0\nFIN: BRA.S FIN\n", "D0 = 42, A7 = $7F00", "D0 = 42, A7 = $7F00"
    },
#include "AcademySources10_impl.h"
};
inline constexpr unsigned studioExampleCount = sizeof(studioExamples42)/sizeof(studioExamples42[0]);
static_assert(studioExampleCount == 74, "Academy catalog size");
struct AcademyTitle10 {
    const char* fr;
    const char* en;
};
static constexpr AcademyTitle10 academyTitles10[] = {
#include "AcademyTitles10_impl.h"
};
inline const char* studioExampleTitle(unsigned i, bool en) {
    if (i >= studioExampleCount) return "";
    if (i < 8) return studioExamples42[i].name;
    return en ? academyTitles10[i-8].en : academyTitles10[i-8].fr;
}
