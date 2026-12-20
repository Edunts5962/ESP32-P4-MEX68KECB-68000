        ORG $3200
        MOVE.B #3,$10041.L
        MOVE.B #$15,$10041.L
WAIT    BTST #0,$10041.L
        BEQ.S WAIT
        MOVE.B $10043.L,D0
TXWAIT  BTST #1,$10041.L
        BEQ.S TXWAIT
        MOVE.B D0,$10043.L
        BRA.S WAIT
        END
