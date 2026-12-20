; Sauvegarde MOVEM / Multiple register save
; Academy level 4
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #11,D0
    MOVEQ #22,D1
    MOVEM.L D0-D1,-(SP)
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEM.L (SP)+,D0-D1
fin: BRA.S fin
