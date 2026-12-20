ORG $2400
; Multiplication signee / Signed multiplication
; D0 = $FFFFFFD6
MOVEQ #-6,D0
MULS #7,D0
FIN: BRA.S FIN
