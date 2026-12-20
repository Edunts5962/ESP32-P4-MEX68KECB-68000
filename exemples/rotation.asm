    ORG     $1080
START:
    MOVEQ   #1,D0
LOOP:
    ROL.B   #1,D0
    MOVE.B  D0,($1100).W
    BRA.S   LOOP
