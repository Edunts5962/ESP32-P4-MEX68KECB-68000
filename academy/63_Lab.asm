ORG $2400
; Addition signee / Signed addition
; D0 = $00000003
MOVEQ #-4,D0
ADDQ.L #7,D0
FIN: BRA.S FIN
