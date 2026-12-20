; Valeur absolue / Absolute value
; Academy level 3
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #-24,D0
    NEG.L D0
fin: BRA.S fin
