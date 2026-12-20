    ORG     $1700
START:
    MOVEQ   #0,D0
    MOVE.L  #HANDLER,($64).W
    STOP    #$2000
HOLD:
    BRA.S   HOLD
HANDLER:
    ADDQ.L  #1,D0
    RTE
