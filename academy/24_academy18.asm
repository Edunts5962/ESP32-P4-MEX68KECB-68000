; Adresse indirecte / Indirect addressing
; Academy level 2
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    LEA $2800.W,A0
    MOVEQ #42,D0
    MOVE.B D0,(A0)
fin: BRA.S fin
