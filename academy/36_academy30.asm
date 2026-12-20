; Moyenne entiere / Integer mean
; Academy level 3
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #13,D0
    ADDI.L #9,D0
    LSR.L #1,D0
fin: BRA.S fin
