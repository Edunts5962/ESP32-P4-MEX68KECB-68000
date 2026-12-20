; Somme de deux octets / Sum two bytes
; Academy level 3
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVE.W #$0305,$2800.W
    MOVE.B $2800.W,D0
    ADD.B $2801.W,D0
fin: BRA.S fin
