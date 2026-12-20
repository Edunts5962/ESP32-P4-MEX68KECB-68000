; Pre-decrementation / Predecrement
; Academy level 2
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    LEA $2802.W,A0
    MOVEQ #17,D0
    MOVE.W D0,-(A0)
fin: BRA.S fin
