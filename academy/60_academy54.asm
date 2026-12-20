; Precharge timer PI/T / PI/T timer preload
; Academy level 5
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVE.B #0,$10021.L
    MOVE.B #$12,$10027.L
    MOVE.B #$34,$10029.L
    MOVE.B #$56,$1002B.L
fin: BRA.S fin
