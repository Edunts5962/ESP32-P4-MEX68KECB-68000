; Empiler une adresse PEA / Push effective address
; Academy level 4
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    PEA $2800.W
    MOVE.L (SP)+,D0
fin: BRA.S fin
