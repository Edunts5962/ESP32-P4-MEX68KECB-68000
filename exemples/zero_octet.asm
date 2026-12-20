    ORG $1680
    MOVEQ #-1,D0
    ADDQ.B #1,D0
    MOVE.B D0,$1500.W
fin: BRA.S fin
