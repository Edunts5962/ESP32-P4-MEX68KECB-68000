; Comparaison signee / Signed comparison
; Academy level 2
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #-1,D0
    CMPI.L #1,D0
    SLT D1
fin: BRA.S fin
