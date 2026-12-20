    ORG $1000
    CMP.B #$30,D0
    BLT.S erreur
    CMP.B #$39,D0
    BGT.S lettre
    masque: AND.L #15,D0
    fin: BRA.S fin
    lettre: CMP.B #$41,D0
    BLT.S erreur
    CMP.B #$46,D0
    BGT.S erreur
    SUB.B #7,D0
    BRA.S masque
    erreur: MOVE.L #255,D0
    JMP $1012.W
