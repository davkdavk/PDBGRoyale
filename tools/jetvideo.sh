#!/bin/sh
# Render a jetski ride to an MP4 without a display (needs xvfb-run, Mesa's software renderer and ffmpeg).
#   tools/jetvideo.sh OUT.mp4 [START_S] [SECONDS] [game flags...]
# START_S: seconds into the course run before recording (default 95: lap three, the biggest waves); SECONDS: how long
# (default 20). The autopilot rides the buoy course; extra flags go to the game (e.g. --jetlean 1 to watch it dive).
# Your own jetski model is used if it is in a models folder the game reads (see docs/jetski.cfg); the video is for
# you to watch, not to share: it shows a licensed model.
set -e
cd "$(dirname "$0")/.."
out=$1; start=${2:-95}; secs=${3:-20}; shift; [ $# -gt 0 ] && shift; [ $# -gt 0 ] && shift
tmp=$(mktemp -d)
xvfb-run -a -s "-screen 0 1280x720x24" ./fogcityfury --nosave --track 1 --state 3 --mode 1 --onjet --jetgrid --jetauto \
    --size 854 480 --skip $((start * 60)) --frames $((secs * 60)) --shotevery 2 --shot "$tmp/f.bmp" "$@" > "$tmp/report.json"
ffmpeg -loglevel error -y -f image2 -c:v bmp -framerate 30 -start_number 0 -i "$tmp/f.bmp.%03d" -c:v libx264 -preset veryfast -crf 23 -pix_fmt yuv420p "$out"
rm -rf "$tmp"
echo "$out: ${secs}s from ${start}s"
