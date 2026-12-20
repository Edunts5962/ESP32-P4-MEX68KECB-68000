; Valeur signee / Signed immediate
; Academy level 1
    ORG $2400
    MOVEQ #0,D0
    MOVEQ #0,D1
    MOVEQ #-5,D0
fin: BRA.S fin
