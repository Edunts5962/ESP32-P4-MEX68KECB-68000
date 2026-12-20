; MC68000 - 03_Calcul.asm
; FR: D0 = 3 apres 5 STEP
; EN: D0 = 3 after 5 STEP
; Assemble, load, STEP. Final self-branch intentionally stops progress.
ORG $1400
MOVEQ #6,D0
ADDQ.L #2,D0
SUBQ.L #1,D0
MULU #3,D0
DIVU #7,D0
FIN: BRA.S FIN
