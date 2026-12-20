        ORG $3100
        MOVE.B #0,$10021.L
        MOVE.B #0,$10027.L
        MOVE.B #0,$10029.L
        MOVE.B #31,$1002B.L
        MOVE.B #1,$10035.L
        MOVE.B #1,$10021.L
WAIT    BTST #0,$10035.L
        BEQ.S WAIT
        MOVE.B #0,$10021.L
        MOVEQ #1,D0
DONE    BRA.S DONE
        END
