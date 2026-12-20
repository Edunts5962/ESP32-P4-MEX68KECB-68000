; Mot et octet faible / Word and low byte
; Academy level 1
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVE.L #$12345678,D0
    MOVE.W #$ABCD,D0
fin: BRA.S fin
