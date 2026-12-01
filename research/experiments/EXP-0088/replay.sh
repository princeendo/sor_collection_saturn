#!/bin/zsh
# EXP-0088: replay $003162 with the new handlers forced by pokes.
cd ${0:A:h}/../../..
e=local/exp88
ROUTE="$(head -c 6000 research/experiments/EXP-0068/route-all-air.txt | sed 's/ [^ ]*$//')"
typeset -A P
P=(
  w2a "FC42=0002 FC44=000A"
  w2c "FC42=0002 FC44=000C"
  w2hi "FC42=0002 FC44=000A FC72=FFFE"
  w2lo "FC42=0002 FC44=000C FC72=8040"
  flat "FC42=0004 FC44=0008"
  s0 "FC42=0004 FC44=0008 FC22=FE40 FC72=1234"
  s1 "FC42=0004 FC44=0008 FC22=FE40 FC72=1235"
  s2 "FC42=0004 FC44=0008 FC22=FE40 FC72=1236"
  s3 "FC42=0004 FC44=0008 FC22=FE40 FC72=1237"
  scarry "FC42=0004 FC44=0008 FC22=FE40 FC72=FF00"
  scarry2 "FC42=0004 FC44=0008 FC22=FE40 FC72=FE02"
  sborrow "FC42=0004 FC44=0008 FC22=FE40 FC72=0101"
  sborrow2 "FC42=0004 FC44=0008 FC22=FE40 FC72=0003"
  s0e "FC42=000E FC44=0010 FC22=FE40 FC72=8E52"
  s10 "FC42=0010 FC44=0004"
)
for k v in ${(kv)P}; do
  ROM=local/inputs/streets-of-rage-2-usa.md CANDIDATES=native REPLAY_FIRST_FRAME=2000 REPLAY_EVERY=7 \
    REPLAY_RANDOM=1 REPLAY_MAX=64 REPLAY_POKE="$v" REPLAY_RUN_OPTS=--hold-life ROUTE="$ROUTE" \
    tools/mdrt/replay.sh 3162 $e/replay-$k > $e/replay-$k.log 2>&1
  echo "$k exit $? $(grep -iE 'match|differ|ok|fail' $e/replay-$k.log | tail -1)"
done
