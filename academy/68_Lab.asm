ORG $2400
; Decalage arithmetique / Arithmetic shift
; D0 = $FFFFFFFE
MOVEQ #-8,D0
ASR.L #2,D0
FIN: BRA.S FIN
