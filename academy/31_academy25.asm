; Quotient et reste / Quotient and remainder
; Academy level 3
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #29,D0
    DIVU #5,D0
    SWAP D0
fin: BRA.S fin
