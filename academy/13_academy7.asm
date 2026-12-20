; Masque AND / AND mask
; Academy level 2
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #90,D0
    ANDI.B #$0F,D0
fin: BRA.S fin
