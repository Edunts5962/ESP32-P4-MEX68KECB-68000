; Test de bit / Bit test
; Academy level 2
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #4,D0
    BTST #2,D0
    BTST #1,D0
fin: BRA.S fin
