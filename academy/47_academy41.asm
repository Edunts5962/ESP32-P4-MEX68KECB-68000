; Adresse effective LEA / Effective address
; Academy level 4
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    LEA $2800.W,A0
    LEA 6(A0),A1
fin: BRA.S fin
