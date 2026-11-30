#!/bin/zsh
# step.sh RUN_DIR BUILD_ID WALL_SECONDS CAPTURE(0|1) TAG: resume Mednafen from the run's autosave, muted (sound off)
cd ${0:A:h}/../../..
dst=$1; rm -f $dst/mednafen.lck $dst/capture.mov
cue=$(ls $PWD/build/saturn-sor2-bench.$2/satiator/*.cue)
cap=(); [ $4 = 1 ] && cap=(-qtrecord $PWD/$dst/capture.mov)
MEDNAFEN_HOME=$PWD/$dst /opt/homebrew/bin/mednafen -ss.cart extram4 -ss.dbg_cem full -autosave 1 -force_module ss -sound 0 -nothrottle 1 -ss.region_autodetect 0 -ss.region_default na -video.glvsync 0 -video.blit_timesync 0 $cap "$cue" > $dst/mednafen-$5.log 2>&1 & pid=$!
sleep $3; kill -INT $pid; wait $pid
if [ $4 = 1 ]; then ffmpeg -nostdin -loglevel error -y -sseof -0.3 -i $dst/capture.mov -frames:v 1 -vf 'scale=704:480:flags=neighbor,setsar=1' $dst/last-$5.png; rm -f $dst/capture.mov; echo $dst/last-$5.png; fi
