; MC68000 - 04_Copie.asm
; FR: RAM $1500 = 12 34 56 78
; EN: RAM $1500 = 12 34 56 78
; Assemble, load, STEP. Final self-branch intentionally stops progress.
ORG $1400
LEA TABLE(PC),A0
LEA $1500,A1
MOVE.W (A0)+,(A1)+
MOVE.W (A0)+,(A1)+
FIN: BRA.S FIN
TABLE: DC.W $1234,$5678
