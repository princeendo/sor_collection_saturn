#!/bin/zsh
# EXP-0088: replay the object pass $020BDC, its linked-sprite chain forced by pokes
# (large object +$1F naming small objects at $FFFA00 + 32 * n) and taken naturally.
cd ${0:A:h}/../../..
e=local/exp88
R6="$(head -c 6000 research/experiments/EXP-0068/route-all-air.txt | sed 's/ [^ ]*$//')"
RALL="$(cat research/experiments/EXP-0068/route-all-air.txt)"
run() { # label first_frame route pokes
  ROM=local/inputs/streets-of-rage-2-usa.md CANDIDATES="native forced" REPLAY_FIRST_FRAME=$2 REPLAY_EVERY=7 \
    REPLAY_RANDOM=1 REPLAY_MAX=64 REPLAY_POKE="$4" REPLAY_RUN_OPTS=--hold-life ROUTE="$3" \
    tools/mdrt/replay.sh 20BDC $e/rp-$1 > $e/rp-$1.log 2>&1
  echo "$1 exit $? $(grep -o 'handed back at entry: [0-9]*' $e/rp-$1.log | tr '\n' ' ') $(grep 'captures .* different' $e/rp-$1.log | tr '\n' ' ')"
}
run one 2000 "$R6" "EF1F=01"
run chain 2000 "$R6" "EF1F=01 FA3F=02 F01F=03"
run medium 2000 "$R6" "F71F=05 F79F=05"
run natural 132001 "$RALL" ""
