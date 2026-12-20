; Entrees port B / Port B inputs
; Academy level 5
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVE.B #0,$10007.L
    MOVE.B $10013.L,D0
fin: BRA.S fin
