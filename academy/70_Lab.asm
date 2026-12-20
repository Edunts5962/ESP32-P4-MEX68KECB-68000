ORG $2400
; Bit efface / Clear bit
; D0 = $0000001F
MOVEQ #$3F,D0
BCLR #5,D0
FIN: BRA.S FIN
