; Somme via DBRA / Sum using DBRA
; Academy level 3
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #0,D0
    MOVEQ #2,D1
boucle: ADDQ.L #2,D0
    DBRA D1,boucle
    NOP
fin: BRA.S fin
