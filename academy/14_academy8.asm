; Combinaison OR / OR bits
; Academy level 2
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #18,D0
    ORI.B #$40,D0
fin: BRA.S fin
