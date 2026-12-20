; Sorties port A / Port A outputs
; Academy level 5
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVE.B #$FF,$10005.L
    MOVE.B #$A5,$10011.L
    MOVE.B $10011.L,D0
fin: BRA.S fin
