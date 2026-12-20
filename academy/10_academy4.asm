; Ecriture octet / Byte store
; Academy level 1
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #42,D0
    MOVE.B D0,$2800.W
    MOVEQ #0,D0
    MOVE.B $2800.W,D0
fin: BRA.S fin
