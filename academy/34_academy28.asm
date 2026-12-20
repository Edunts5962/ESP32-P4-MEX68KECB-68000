; Double et triple / Double and triple
; Academy level 3
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #11,D0
    MOVE.L D0,D1
    ADD.L D0,D0
    ADD.L D1,D0
fin: BRA.S fin
