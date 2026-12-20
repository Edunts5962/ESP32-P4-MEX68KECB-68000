; Masque interruption SR / SR interrupt mask
; Academy level 4
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVE #$2300,SR
    MOVE #$2700,SR
fin: BRA.S fin
