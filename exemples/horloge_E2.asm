    ORG     $1120
START:
LOOP:
    MOVE.L  ($40000).L,D0
    MOVE.L  D0,($1100).W
    BRA.S   LOOP
