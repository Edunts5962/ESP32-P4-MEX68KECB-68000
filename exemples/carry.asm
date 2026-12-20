    ORG $1600
    MOVE.L #$FF,D0
    ADDQ.B #1,D0
    fin: BRA.S fin
