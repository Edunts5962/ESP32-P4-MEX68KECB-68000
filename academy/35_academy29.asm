; Puissance de deux / Power of two
; Academy level 3
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #1,D0
    LSL.L #5,D0
fin: BRA.S fin
