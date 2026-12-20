ORG $2400
; Complement / Bitwise complement
; D0 = $FFFFFFFF
MOVEQ #0,D0
NOT.L D0
FIN: BRA.S FIN
