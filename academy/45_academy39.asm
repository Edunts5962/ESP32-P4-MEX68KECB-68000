; Appel JSR et retour / JSR and return
; Academy level 4
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #1,D0
    JSR routine
    NOP
    BRA.S fin
routine: ADDQ.L #1,D0
    RTS
fin: BRA.S fin
