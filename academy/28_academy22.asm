; Difference et signe / Difference and sign
; Academy level 3
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #3,D0
    SUBI.L #8,D0
fin: BRA.S fin
