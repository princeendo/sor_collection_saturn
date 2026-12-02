#!/bin/zsh
# EXP-0092: replay the player native $00B4CC (natural captures, native and
# forced), then the parity gates and the whole-route host run.
cd ${0:A:h}/../../..
e=local/exp92
R6="$(head -c 6000 research/experiments/EXP-0068/route-all-air.txt | sed 's/ [^ ]*$//')"
RALL="$(cat research/experiments/EXP-0068/route-all-air.txt)"
run() { # label first_frame route [pokes] [max]
  ROM=local/inputs/streets-of-rage-2-usa.md CANDIDATES="native forced" REPLAY_FIRST_FRAME=$2 REPLAY_EVERY=7 \
    REPLAY_RANDOM=1 REPLAY_MAX=${5:-256} REPLAY_POKE="${4:-}" REPLAY_RUN_OPTS=--hold-life ROUTE="$3" \
    tools/mdrt/replay.sh B4CC $e/rp-$1 > $e/rp-$1.log 2>&1
  echo "replay $1 exit $? $(grep -o 'handed back at entry: [0-9]*\|handed off part way: [0-9]*' $e/rp-$1.log | tr '\n' ' ') $(grep 'captures .* different' $e/rp-$1.log | tr '\n' ' ')"
}
run s1 2000 "$R6"
run sway 95000 "$RALL"
# Buttons off ($FFFCC9 set), with and without a button pressed.
run nobuttons 2000 "$R6" "FCC9=01" 64
run nobuttons-b7 2000 "$R6" "FCC9=01 d7=00FF" 64
# Flags bit 0 (EXP-0092): the slope (stage $04 section $08: $0001; stage $00
# section $0C: $0003) and the wall (stage $08 section $06: $0005), with the
# player's X moved so the clamps happen.
for area in "0004 0008" "0000 000C" "0008 0006"; do
  for x in 0000 0040 0100 0180; do
    run "f${area% *}-${area#* }-x$x" 2000 "$R6" "FC42=${area% *} FC44=${area#* } a2+20=$x" 32
  done
done
for t in exact bulk transfer; do
  NATIVES=1 TIMING=$t AOT_MAX_INSNS=9000 tools/mdrt/sor2_parity.sh $e/p-$t > $e/p-$t.log 2>&1
  echo "parity $t exit $? $(grep -E 'PARITY' $e/p-$t.log | tr '\n' ' ') $(grep -o 'excused [0-9]*' $e/p-$t.log | tail -1)"
done
for r in air brawl grapple; do
  NATIVES=1 TIMING=transfer AOT_MAX_INSNS=9000 HOLD_LIFE=1 PPM_EVERY=600 \
    ROUTE_FILE=research/experiments/EXP-0068/route-all-$r.txt tools/mdrt/sor2_parity.sh $e/p-all-$r > $e/p-all-$r.log 2>&1
  echo "parity all-$r exit $? $(grep -E 'PARITY' $e/p-all-$r.log | tr '\n' ' ')"
done
rm -rf $e/rp-*/ $e/p-*/
