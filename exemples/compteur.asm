    ORG     $1000
START:
    MOVEQ   #0,D0
LOOP:
    ADDQ.L  #1,D0
    MOVE.B  D0,($1100).W
    BRA.S   LOOP
