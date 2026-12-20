    ORG     $10A0
START:
    MOVE.B  #$FF,($10005).L
    MOVEQ   #1,D0
LOOP:
    MOVE.B  D0,($10011).L
    ROL.B   #1,D0
    BRA.S   LOOP
