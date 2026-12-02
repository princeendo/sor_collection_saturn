#!/bin/zsh
# EXP-0093: replay the group runner $010AF0 (natural captures, native and forced) and the parity gates.
cd ${0:A:h}/../../..
e=local/exp93
R6="$(head -c 6000 research/experiments/EXP-0068/route-all-air.txt | sed 's/ [^ ]*$//')"
RALL="$(cat research/experiments/EXP-0068/route-all-air.txt)"
run() { # label first_frame route
  ROM=local/inputs/streets-of-rage-2-usa.md CANDIDATES="native forced" REPLAY_FIRST_FRAME=$2 REPLAY_EVERY=7 \
    REPLAY_RANDOM=1 REPLAY_MAX=256 REPLAY_RUN_OPTS=--hold-life ROUTE="$3" \
    tools/mdrt/replay.sh 10AF0 $e/ra-$1 > $e/ra-$1.log 2>&1
  echo "replay $1 exit $? $(grep -o 'ran 68000 code through m68k_call: [0-9]*\|handed back at entry: [0-9]*\|handed off part way: [0-9]*' $e/ra-$1.log | tr '\n' ' ') $(grep 'captures .* different' $e/ra-$1.log | tr '\n' ' ')"
}
run s1 2000 "$R6"
run sway 95000 "$RALL"
run late 130000 "$RALL"
for t in exact bulk transfer; do
  NATIVES=1 TIMING=$t AOT_MAX_INSNS=9000 tools/mdrt/sor2_parity.sh $e/p-$t > $e/p-$t.log 2>&1
  echo "parity $t exit $? $(grep -E 'PARITY' $e/p-$t.log | tr '\n' ' ') $(grep -o 'excused [0-9]*' $e/p-$t.log | tail -1)"
done
for r in air brawl grapple; do
  NATIVES=1 TIMING=transfer AOT_MAX_INSNS=9000 HOLD_LIFE=1 PPM_EVERY=600 \
    ROUTE_FILE=research/experiments/EXP-0068/route-all-$r.txt tools/mdrt/sor2_parity.sh $e/p-all-$r > $e/p-all-$r.log 2>&1
  echo "parity all-$r exit $? $(grep -E 'PARITY' $e/p-all-$r.log | tr '\n' ' ')"
done
rm -rf $e/ra-*/ $e/p-*/
