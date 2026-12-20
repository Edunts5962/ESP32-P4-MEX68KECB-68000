    ORG     $1040
START:
    MOVEQ   #$7F,D0
    ADDQ.B  #1,D0
    NEG.B   D0
    CLR.B   D0
HOLD:
    BRA.S   HOLD
