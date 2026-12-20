; Branchement pris / Taken branch
; Academy level 2
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #0,D0
    TST.L D0
    BEQ.S cible
    MOVEQ #99,D0
cible: MOVEQ #7,D0
fin: BRA.S fin
