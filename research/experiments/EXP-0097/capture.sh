#!/bin/zsh
# EXP-0097: the Saturn picture of guest frame FRAME on the air route.
# Usage: capture.sh FRAME LABEL [RENDER]  ->  local/exp97/pic/LABEL-FRAME.ppm
# An image built with BENCH_STOP_FRAME=FRAME runs muted and unthrottled
# without capture until it holds that frame; Mednafen then resumes from the
# autosave for a few seconds with a capture, and the last captured frame is
# kept at the Saturn's own resolution.
cd ${0:A:h}/../../..
f=$1; lab=$2; render=${3:-emulated}; e=local/exp97; p=local/exp93/prep-runners
mkdir -p $e/pic $e/raw
env GAME=sor2 PORT_BENCH=1 BENCH_CHECK=1 BENCH_FRAMES=1 TIMING=transfer NATIVES=1 BENCH_PACED=1 PORT_SSHOFF=1 \
  BENCH_STOP_FRAME=$f RENDER=$render BENCH_ROUTE_INC=$p/route.inc BENCH_CHECK_INC=$p/check.inc \
  saturn/port/build.sh > $e/build-$lab-$f.log 2>&1 || { echo "build failed"; exit 1; }
d=$(grep -o "build/saturn-sor2-bench\.[A-Za-z0-9]*" $e/build-$lab-$f.log | tail -1)
secs=$(( f * 100 / 5992 + 120 ))
NO_CAPTURE=1 FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
  tools/saturn/run_bench.sh $d $e/raw $lab-$f $secs > $e/run-$lab-$f.log 2>&1
run=$(ls -d $e/raw/$lab-$f.* | tail -1)
got=$(./invenv.sh python -m tools.saturn.frame_records summary --partial $run/mcs/*.mca 2>/dev/null | head -1 | awk '{print $1}')
# The hold comes after the frame is shown and before its record is kept.
if [ "$got" != "$((f - 1))" ]; then echo "$lab-$f: run kept $got frame records, not $((f - 1))"; rm -rf $d $run; exit 1; fi
cue=$(ls $PWD/$d/satiator/*.cue); rm -f $run/mednafen.lck
MEDNAFEN_HOME=$PWD/$run /opt/homebrew/bin/mednafen -ss.cart extram4 -ss.dbg_cem full -autosave 1 -force_module ss \
  -sound 0 -nothrottle 1 -ss.region_autodetect 0 -ss.region_default na -video.glvsync 0 -video.blit_timesync 0 \
  -qtrecord $PWD/$run/capture.mov "$cue" > $run/resume.log 2>&1 & pid=$!
sleep 4; kill -INT $pid; wait $pid
# Mednafen records the Saturn picture 10,560 x 480: in the port's 320-wide
# mode that is 330 pixels of 32 units (the 320 dots and a 5-dot border each
# side) by 240 lines of 2, so nearest-neighbor to 330 x 240 and a crop of 5
# dots each side gives its own pixels (the 224 lines inside 240).
ffmpeg -nostdin -loglevel error -y -sseof -0.3 -i $run/capture.mov -frames:v 1 \
  -vf scale=330:240:flags=neighbor,crop=320:240:5:0 \
  -pix_fmt rgb24 $e/pic/$lab-$f.ppm
echo "$lab-$f: $(head -c 20 $e/pic/$lab-$f.ppm | head -2 | tail -1)"
rm -rf $d $run
