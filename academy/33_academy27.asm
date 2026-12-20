; Conversion ASCII / ASCII conversion
; Academy level 3
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #55,D0
    SUBI.B #$30,D0
fin: BRA.S fin
