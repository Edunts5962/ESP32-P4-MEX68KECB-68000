    ORG     $1400
    MOVEQ   #3,D0
    ADDQ.B  #2,D0
    MOVE.B  D0,($1500).W
    MOVEQ   #-28,D7
    TRAP    #14
