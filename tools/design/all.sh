#!/bin/bash
# every picture in full size (about an hour on two cores), then: python3 assets.py OUTDIR ../../res   (pip install bpy)
cd "$(dirname "$0")"; O=$1; mkdir -p $O
python3 scene.py $O 100 72 night; python3 scene.py $O 100 56 beam; python3 scene.py $O 100 56 glow; python3 scene.py $O 100 40 farm
python3 scene.py $O 100 96 ship; python3 scene.py $O 100 48 shipglow; python3 front.py $O 100 88 easy; python3 front.py $O 100 88 pro
python3 front.py $O 100 160 easy name; python3 front.py $O 100 40 easy glow; python3 front.py $O 100 40 pro glow; python3 scene.py $O 100 40 cow; python3 front.py $O 100 32 knob
echo done > $O/done
