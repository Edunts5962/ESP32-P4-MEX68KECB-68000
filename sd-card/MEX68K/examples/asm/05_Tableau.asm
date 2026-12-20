; MC68000 - 05_Tableau.asm
; FR: D0 = 30 apres 4 STEP
; EN: D0 = 30 after 4 STEP
; Assemble, load, STEP. Final self-branch intentionally stops progress.
ORG $1400
LEA TABLE(PC),A0
MOVEQ #0,D0
MOVE.W (A0)+,D0
ADD.W (A0),D0
FIN: BRA.S FIN
TABLE: DC.W 10,20
