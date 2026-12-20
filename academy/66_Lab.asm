ORG $2400
; Echange des mots / Swap words
; D0 = $56781234
MOVE.L #$12345678,D0
SWAP D0
FIN: BRA.S FIN
