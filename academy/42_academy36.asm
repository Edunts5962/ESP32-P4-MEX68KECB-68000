; Empiler et depiler / Push and pop
; Academy level 4
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #42,D0
    MOVE.L D0,-(SP)
    MOVEQ #0,D0
    MOVE.L (SP)+,D0
fin: BRA.S fin
