; Produit signe / Signed product
; Academy level 3
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #-6,D0
    MULS #7,D0
fin: BRA.S fin
