; Port A mixte / Mixed port A
; Academy level 5
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVE.B #$F0,$10005.L
    MOVE.B #$A0,$10011.L
    MOVE.B $10011.L,D0
fin: BRA.S fin
