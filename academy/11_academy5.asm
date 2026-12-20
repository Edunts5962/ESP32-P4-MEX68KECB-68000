; Ordre des octets / Big endian word
; Academy level 1
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVE.W #$1234,$2800.W
    MOVEQ #0,D0
    MOVE.W $2800.W,D0
fin: BRA.S fin
