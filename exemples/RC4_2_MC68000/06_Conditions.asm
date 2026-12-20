; MC68000 - 06_Conditions.asm
; FR: D1 = 1 si egalite
; EN: D1 = 1 when equal
; Assemble, load, STEP. Final self-branch intentionally stops progress.
ORG $1400
MOVEQ #7,D0
CMPI.L #7,D0
BEQ.S EGAL
MOVEQ #0,D1
BRA.S FIN
EGAL: MOVEQ #1,D1
FIN: BRA.S FIN
