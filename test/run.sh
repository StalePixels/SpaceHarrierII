#!/bin/bash
# Runs scenarios of the game: test/run.sh NAME... The README has what each checks.
cd "$(dirname "$0")/.." || exit 1
: "${SH2_ORIGINALS:?set SH2_ORIGINALS to the folder of the two disk images}"
: "${SH2_RUNS:?set SH2_RUNS to a folder for the results}"
: "${PINESY_HARNESS:?set PINESY_HARNESS to the folder of pinesy-harness}"
: "${PINESY_HARNESS_IMAGES:?set PINESY_HARNESS_IMAGES to a folder for the clones of the SD card}"
export SH2_A="$SH2_ORIGINALS/Space Harrier 2 - Side A.dsk"
export SH2_B="$SH2_ORIGINALS/Space Harrier 2 - Side B.dsk"
TYPE=${BUILD_TYPE:-release}
export SH2_NEX=$PWD/build/$TYPE/SpaceHarrierII.nex SH2_MAP=$PWD/build/$TYPE/tmp/SpaceHarrierII.map
export PINESY_HARNESS_RUNS=$SH2_RUNS
export SH2_OFFSETS=$SH2_RUNS/offsets.lua
mkdir -p "$SH2_RUNS" "$PINESY_HARNESS_IMAGES"
python3 test/offsets.py "$SH2_OFFSETS" || exit 1
fail=0
for name; do
    export PINESY_HARNESS_PROBE=$PWD/test/$name.lua
    [ -f "$PINESY_HARNESS_PROBE" ] || PINESY_HARNESS_PROBE=$PWD/test/play.lua
    # SH2_SECONDS takes the place of the scenario's own time
    if [ -n "$SH2_SECONDS" ]; then
        sed "s/^seconds .*/seconds $SH2_SECONDS/" "test/scenarios/$name.scn" > "$SH2_RUNS/$name.scn"
    else
        cp "test/scenarios/$name.scn" "$SH2_RUNS/$name.scn"
    fi
    "$PINESY_HARNESS/run.py" "$SH2_RUNS/$name.scn" > "$SH2_RUNS/$name.log" 2>&1 || { echo "$name: the run failed"; fail=1; }
    python3 test/check.py "$name" "$SH2_RUNS/$name/latest" || fail=1
done
exit $fail
