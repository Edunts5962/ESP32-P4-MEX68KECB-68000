ORG $2400
; Decalage logique / Logical shift
; D0 = $00000004
MOVEQ #16,D0
LSR.L #2,D0
FIN: BRA.S FIN
