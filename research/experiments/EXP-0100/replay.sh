#!/bin/zsh
# EXP-0100: replay $0030C0 (the LZ decompressor) against its native, on the
# first 30,000 frames of air (calls from boot, stage loads and in play),
# then with D0 poked to take the X-flag paths of the block header.
# Usage: replay.sh [MAX]
cd ${0:A:h}/../../..
e=local/exp100
ROUTE="$(head -c 9000 research/experiments/EXP-0068/route-all-air.txt | sed 's/ [^ ]*$//')"
for k v in plain "" d0x "d0=0000FF00" d0y "d0=12345678"; do
  for run in "" 3000 20000; do
  env ${run:+REPLAY_RUN_CYCLES=$run} ROM=local/inputs/streets-of-rage-2-usa.md CANDIDATES=native REPLAY_EVERY=1 REPLAY_MAX=${1:-256} \
    REPLAY_POKE="$v" REPLAY_RUN_OPTS=--hold-life ROUTE="$ROUTE" \
    tools/mdrt/replay.sh 30C0 $e/replay-$k$run > $e/replay-$k$run.log 2>&1
  echo "$k ${run:-unlimited} exit $? $(grep -E 'captures (that|[0-9])' $e/replay-$k$run.log | tr '\n' ' ')"
  done
done
