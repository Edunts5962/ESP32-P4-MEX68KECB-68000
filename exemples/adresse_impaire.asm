    ORG     $10C0
START:
    MOVE.W  ($1101).W,D0
HOLD:
    BRA.S   HOLD
