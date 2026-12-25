#!/bin/bash
# go.sh <name> <frames> <every>: fresh copy of base card "t1", run name.txt, sheet name.png
x=$1; rm -rf t$x; mkdir t$x; cp -r t2/Azahar t$x/; D=t$x/Azahar/sdmc/3ds/HarvestMoon64; cp ../hm64/game/build-3ds/HarvestMoon64_3DS.3dsx $D/
timeout 400 ./runner ./core.so $D/HarvestMoon64_3DS.3dsx t$x $2 $3 $x.txt > t$x.log 2>&1
python3 sheet.py $x.png 6 $(ls t$x/f0*.ppm | tail -${4:-24}); grep -v 'stats:\|rt64-3ds: \(list\|gfx task\)' $D/log.txt | tail -3 | cut -c1-200; grep -o 'stats: [0-9]* dl/s (late [0-9]*' $D/log.txt | tail -2
