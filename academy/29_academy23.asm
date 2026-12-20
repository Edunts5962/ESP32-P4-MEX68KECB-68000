; Produit non signe / Unsigned product
; Academy level 3
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #12,D0
    MULU #7,D0
fin: BRA.S fin
