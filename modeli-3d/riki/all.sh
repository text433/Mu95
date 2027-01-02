#!/bin/bash
# all.sh [draft]: every item, four at a time. MU_ITEMS = the client's Content/item
cd "$(dirname "$0")"
export PY=${PY:-python} MU_WORK=${MU_WORK:-/tmp/mu-3d}
export MU_OUT=${MU_OUT:-$MU_WORK/spelei}
: "${MU_ITEMS:?set MU_ITEMS to <Mu-Linux>/client/bin/Client/Content/item}"
mkdir -p "$MU_WORK"
printf '%s\n' Staff05 Sword15 Axe08 Shield06 Potion04 Jewel01 | OMP_NUM_THREADS=1 xargs -P4 -I{} sh -c "$PY make.py $1 {} > $MU_WORK/{}.log 2>&1"
grep -hE "MADE|Error|line " "$MU_WORK"/*.log
$PY export.py 2>&1 | grep -E "tris|Error|line "
$PY compare.py "$MU_WORK/salidzinajums.png" 2>&1 | grep -E "size|Error|line "
