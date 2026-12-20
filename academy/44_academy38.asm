; Cadre de pile LINK / LINK stack frame
; Academy level 4
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEA.L #$6000,A6
    LINK A6,#-4
    UNLK A6
fin: BRA.S fin
