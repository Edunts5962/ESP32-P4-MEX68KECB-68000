        ORG $3300
        MOVE.L #$12345678,$020000.L
        MOVE.L $020000.L,D0
        MOVE.W #$ABCD,$02FFFE.L
        MOVE.W $02FFFE.L,D1
DONE    BRA.S DONE
        END
