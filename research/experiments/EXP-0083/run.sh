#!/bin/zsh
# EXP-0083 run helper: run.sh BUILD_DIR LABEL SECONDS (Mednafen, quiet fast profile)
cd ${0:A:h}/../../..
e=local/stage8
NO_CAPTURE=1 FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
  tools/saturn/run_bench.sh $1 $e/raw $2 $3 > $e/run-$2.log 2>&1
echo "ran $2 $? $(ls $e/raw/$2.*/mcs/*.mca 2>/dev/null | head -1)"
