; Mise a un et zero / Set and clear bit
; Academy level 2
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #0,D0
    BSET #5,D0
    BCLR #5,D0
fin: BRA.S fin
