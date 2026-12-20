; Bascule XOR / XOR toggle
; Academy level 2
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #85,D0
    EORI.B #$FF,D0
fin: BRA.S fin
