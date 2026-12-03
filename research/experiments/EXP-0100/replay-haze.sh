#!/bin/zsh
# EXP-0100: replay $003162 with the stage $08 handler at $003596 (the sway
# fight's line scroll): captures from frames 2,000 on (EXP-0088's) with the
# stage and section poked to 8 and 8 and the phase $FC72 varied, then the
# fight's own calls (frames 94,239 on, no pokes).
cd ${0:A:h}/../../..
e=local/exp100
R6="$(head -c 6000 research/experiments/EXP-0068/route-all-air.txt | sed 's/ [^ ]*$//')"
typeset -A P
P=(
  p0 "FC42=0008 FC44=0008 FC72=0000"
  p7 "FC42=0008 FC44=0008 FC72=0077"
  pff "FC42=0008 FC44=0008 FC72=FFFF"
  s10 "FC42=0010 FC44=0008 FC72=1234"
  s06 "FC42=0008 FC44=0006 FC72=0040"
)
for k v in ${(kv)P}; do
  ROM=local/inputs/streets-of-rage-2-usa.md CANDIDATES=native REPLAY_FIRST_FRAME=2000 REPLAY_EVERY=7 \
    REPLAY_RANDOM=1 REPLAY_MAX=32 REPLAY_POKE="$v" REPLAY_RUN_OPTS=--hold-life ROUTE="$R6" \
    tools/mdrt/replay.sh 3162 $e/replay-haze-$k > $e/replay-haze-$k.log 2>&1
  echo "$k exit $? $(grep -E 'captures (that|[0-9])' $e/replay-haze-$k.log | tr '\n' ' ')"
done
ROUTE=$(python3 -c "
left=100000; out=[]
for seg in open('research/experiments/EXP-0068/route-all-air.txt').read().split():
    n,b=seg.split(':'); n=int(n)
    if left<=0: break
    out.append(f'{min(n,left)}:{b}'); left-=n
print(' '.join(out))")
ROM=local/inputs/streets-of-rage-2-usa.md CANDIDATES=native REPLAY_FIRST_FRAME=94300 REPLAY_EVERY=97 \
  REPLAY_MAX=48 REPLAY_RUN_OPTS=--hold-life ROUTE="$ROUTE" tools/mdrt/replay.sh 3162 $e/replay-haze-fight > $e/replay-haze-fight.log 2>&1
echo "fight exit $? $(grep -E 'captures (that|[0-9])' $e/replay-haze-fight.log | tr '\n' ' ')"
