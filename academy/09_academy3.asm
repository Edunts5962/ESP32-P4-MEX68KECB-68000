; Rotation circulaire / Circular rotation
; Academy level 1
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #1,D0
    ROL.B #1,D0
    ROL.B #1,D0
    MOVE.B D0,$2800.W
fin: BRA.S fin
