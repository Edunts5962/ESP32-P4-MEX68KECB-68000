    ORG     $1900
    MOVE.L  #$12345678,D0
    MOVE.B  #$80,D0
    MOVE.W  #$8001,D0
    MOVEA.W D0,A0
    MOVEA.L D0,A1
    MOVE    #$FFFF,CCR
FIN:
    BRA.S   FIN
