ORG $2400
; Division et reste / Division and remainder
; D0 = $00020003
MOVEQ #17,D0
DIVU #5,D0
FIN: BRA.S FIN
