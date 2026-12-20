ORG $2400
; Bit positionne / Set bit
; D0 = $00000020
MOVEQ #0,D0
BSET #5,D0
FIN: BRA.S FIN
