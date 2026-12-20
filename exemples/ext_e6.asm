        ORG $3400
        MOVEQ #0,D0
        MOVEQ #0,D1
        MOVE.L #ISR,$70.W
        MOVE.B #3,$030005.L
WAIT    STOP #$2000
        BRA.S WAIT
ISR     MOVE.B $030001.L,D0
        MOVE.B D0,$030003.L
        MOVE.B #3,$030005.L
        ADDQ.L #1,D1
        RTE
        END
