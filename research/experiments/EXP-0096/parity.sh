#!/bin/zsh
cd ${0:A:h}/../../..
e=local/exp96
for t in exact bulk transfer; do
  NATIVES=1 TIMING=$t AOT_MAX_INSNS=${AOT_MAX_INSNS:-9000} tools/mdrt/sor2_parity.sh $e/p-$t > $e/p-$t.log 2>&1; echo "$t exit $? $(grep -E 'PARITY' $e/p-$t.log | tr '\n' ' ')"
done
for r in air brawl grapple; do
  NATIVES=1 TIMING=transfer AOT_MAX_INSNS=${AOT_MAX_INSNS:-9000} HOLD_LIFE=1 PPM_EVERY=600 \
    ROUTE_FILE=research/experiments/EXP-0068/route-all-$r.txt tools/mdrt/sor2_parity.sh $e/p-all-$r > $e/p-all-$r.log 2>&1
  echo "all-$r exit $? $(grep -E 'PARITY' $e/p-all-$r.log | tr '\n' ' ')"
done
