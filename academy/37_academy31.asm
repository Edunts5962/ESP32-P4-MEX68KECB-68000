; Extraction quartet haut / High nibble
; Academy level 3
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #90,D0
    LSR.B #4,D0
fin: BRA.S fin
