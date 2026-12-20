    ORG     $1420
    MOVEQ   #0,D0
    MOVEQ   #4,D1
LOOP:
    ADDQ.W  #1,D0
    DBRA    D1,LOOP
    MOVE.W  D0,($1502).W
    MOVEQ   #-28,D7
    TRAP    #14
