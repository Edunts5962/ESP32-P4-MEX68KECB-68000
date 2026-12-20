ORG $2400
; Extension de signe / Sign extension
; D0 = $FFFFFF80
MOVEQ #0,D0
MOVE.B #$80,D0
EXT.W D0
EXT.L D0
FIN: BRA.S FIN
