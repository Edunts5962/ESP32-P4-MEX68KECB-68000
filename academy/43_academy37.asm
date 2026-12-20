; Registre USP / User stack pointer
; Academy level 4
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    LEA $7000.W,A0
    MOVE A0,USP
fin: BRA.S fin
