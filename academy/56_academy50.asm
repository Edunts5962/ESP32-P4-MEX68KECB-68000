; Sorties port C / Port C outputs
; Academy level 5
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVE.B #$FF,$10009.L
    MOVE.B #$A5,$10019.L
    MOVE.B $10019.L,D0
fin: BRA.S fin
