; MC68000 - 01_Compteur.asm
; FR: D0 = 5 apres 2 STEP
; EN: D0 = 5 after 2 STEP
; Assemble, load, STEP. Final self-branch intentionally stops progress.
ORG $1400
MOVEQ #3,D0
ADDQ.L #2,D0
FIN: BRA.S FIN
