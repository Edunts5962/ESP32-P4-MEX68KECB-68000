; MC68000 - 02_Decompteur.asm
; FR: D0 = 0, D1 bas = FFFF
; EN: D0 = 0, low D1 = FFFF
; Assemble, load, STEP. Final self-branch intentionally stops progress.
ORG $1400
MOVEQ #3,D0
MOVEQ #2,D1
BOUCLE: SUBQ.L #1,D0
DBRA D1,BOUCLE
FIN: BRA.S FIN
