    ORG $1620
    MOVEQ #-1,D0
    MOVEQ #1,D1
    CMP.B D1,D0
    SGT D2
    SHI D3
    fin: BRA.S fin
