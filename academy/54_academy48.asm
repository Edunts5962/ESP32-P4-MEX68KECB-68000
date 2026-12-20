; Sorties port B / Port B outputs
; Academy level 5
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVE.B #$FF,$10007.L
    MOVE.B #$A5,$10013.L
    MOVE.B $10013.L,D0
fin: BRA.S fin
