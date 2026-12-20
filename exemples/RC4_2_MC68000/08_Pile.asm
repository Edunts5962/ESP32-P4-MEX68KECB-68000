; MC68000 - 08_Pile.asm
; FR: D0 = 42, A7 = $7F00
; EN: D0 = 42, A7 = $7F00
; Assemble, load, STEP. Final self-branch intentionally stops progress.
ORG $1400
LEA $7F00,A7
MOVEQ #42,D0
MOVE.L D0,-(A7)
CLR.L D0
MOVE.L (A7)+,D0
FIN: BRA.S FIN
