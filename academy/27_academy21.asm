; Somme de trois termes / Sum of three terms
; Academy level 3
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #3,D0
    ADDI.L #4,D0
    ADDI.L #5,D0
fin: BRA.S fin
