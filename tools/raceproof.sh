#!/bin/bash
# 3.6.9 a 30 s race on each track (the seven and three of tracks/), built as usual and through the track cache
# (--viacache), in the PC layout and the 360's cell layout (-DFCF_XENOS_CULL): the race reports must be the same except
# for timings and the job counter. Run from anywhere after make: tools/raceproof.sh
cd "$(dirname "$0")/.."
g++ -O2 -std=c++17 -w -DFCF_XENOS_CULL -I/usr/include/SDL2 -D_REENTRANT -o /tmp/fcf_cells src/game.cpp -lSDL2 -lGL -lm
n=0; bad=0
for bin in ./fogcityfury /tmp/fcf_cells; do for t in 0 1 2 3 4 5 6 tracks/dust-bowl.fcft tracks/frostbite.fcft tracks/twin-isles-remix.fcft; do
  if [[ $t == tracks* ]]; then a="--trackfile $t"; else a="--track $t"; fi
  x=$($bin --sim --seconds 30 $a 2>/dev/null | tail -1); y=$($bin --sim --seconds 30 $a --viacache 2>/tmp/vc.err | tail -1)
  n=$((n+1))
  r=$(python3 -c "
import json,sys
a=json.loads(sys.argv[1]); b=json.loads(sys.argv[2])
skip=lambda k: k=='jobRuns' or 'ms' in k.lower() or 'time' in k.lower() and 'race' not in k.lower() or k in ('loadMs','fps','frameMs')
d=[k for k in a if not skip(k) and a.get(k)!=b.get(k)]
print(','.join(d))" "$x" "$y")
  same=$(grep -c "packed again the same: yes" /tmp/vc.err)
  if [ -n "$r" ] || [ "$same" != 1 ]; then bad=$((bad+1)); echo "DIFF $bin $t: fields [$r] repack-same $same"; fi
done; done
echo "$n races, $bad different"
