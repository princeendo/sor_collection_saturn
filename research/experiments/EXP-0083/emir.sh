#!/bin/zsh
# EXP-0083 Emir run: emir.sh DISC_DIR LABEL REFRESHES [EVERY]
cd ${0:A:h}/../../..
R=research/experiments/EXP-0083/raw
run=$R/emir-$2
rm -rf $run; mkdir -p $run
ln -s $PWD/local/mednafen/saturn/firmware/mpr-17933.bin $run/mpr-17933.bin
cue=$(ls $PWD/$1/satiator/*.cue)
(cd $(dirname $cue) && shasum -a 256 -c SHA256SUMS >/dev/null) || { echo "bad sums"; exit 1; }
EMIR_CART=dram_32mbit EMIR_EVERY=${4:-0} $R/step_emir $cue $run \
  420:- 2:R 15:- 2:A 95:- 2:A 100:- 2:L 30:- 2:A 180:- 2:S $3:- > $run/step.log 2>&1
echo "emir $2 exit $? $(ls $run/*.ppm | tail -1)"
