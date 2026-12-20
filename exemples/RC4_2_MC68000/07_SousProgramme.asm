; MC68000 - 07_SousProgramme.asm
; FR: D0 = 8, retour et A7 restaure
; EN: D0 = 8, return and A7 restored
; Assemble, load, STEP. Final self-branch intentionally stops progress.
ORG $1400
LEA $7F00,A7
MOVEQ #4,D0
BSR.S DOUBLE
FIN: BRA.S FIN
DOUBLE: ADD.L D0,D0
RTS
