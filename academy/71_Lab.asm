ORG $2400
; Bit inverse / Toggle bit
; D0 = $00000000
MOVEQ #1,D0
BCHG #0,D0
FIN: BRA.S FIN
