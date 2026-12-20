; Mot long en RAM / Longword in RAM
; Academy level 1
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVE.L #$12345678,$2800.W
    MOVE.L $2800.W,D0
fin: BRA.S fin
