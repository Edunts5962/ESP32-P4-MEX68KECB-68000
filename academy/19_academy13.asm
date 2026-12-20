; Decalage gauche / Logical left shift
; Academy level 2
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #64,D0
    LSL.B #1,D0
    LSL.B #1,D0
fin: BRA.S fin
