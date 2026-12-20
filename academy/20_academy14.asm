; Decalage arithmetique / Arithmetic shift
; Academy level 2
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #-8,D0
    ASR.L #1,D0
fin: BRA.S fin
