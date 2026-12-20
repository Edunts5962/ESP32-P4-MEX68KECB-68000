; Extension de signe / Sign extension
; Academy level 3
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVE.L #$00000080,D0
    EXT.W D0
    EXT.L D0
fin: BRA.S fin
