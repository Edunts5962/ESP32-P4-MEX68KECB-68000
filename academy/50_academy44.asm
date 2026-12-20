; Modification CCR / Condition code register
; Academy level 4
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVE #$0015,CCR
    ANDI #$0004,CCR
fin: BRA.S fin
