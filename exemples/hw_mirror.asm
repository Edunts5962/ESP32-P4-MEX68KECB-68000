        ORG $3000
        MOVE.B #$FF,$10005.L
        MOVE.B #0,$10007.L
LOOP    MOVE.B $10013.L,D0
        MOVE.B D0,$10011.L
        BRA.S LOOP
        END
