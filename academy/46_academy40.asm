; Branchement JMP / Absolute jump
; Academy level 4
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #0,D0
    JMP cible
    MOVEQ #99,D0
cible: MOVEQ #8,D0
fin: BRA.S fin
