    ORG $1660
    att: BTST #0,$10040.L
    BEQ.S att
    MOVE.B $10042.L,$10042.L
    BRA.S att
