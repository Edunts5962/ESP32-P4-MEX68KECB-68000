; Vecteur PI/T / PI/T vector
; Academy level 5
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVE.B #$40,$1000B.L
    MOVE.B $1000B.L,D0
fin: BRA.S fin
