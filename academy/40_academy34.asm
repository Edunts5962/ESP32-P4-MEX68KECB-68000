; Echange de valeurs / Exchange values
; Academy level 3
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #7,D0
    MOVEQ #3,D1
    EXG D0,D1
fin: BRA.S fin
