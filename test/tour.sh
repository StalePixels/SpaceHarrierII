#!/bin/bash
# Plays by itself: test/tour.sh SECONDS WHAT... WHAT is a stage, 0 to 11, or rN, the record
# N of the stage table, or `over`, the end of a game with a name to enter, or `end`, the story. Four at a time. Each line of the result is one run.
cd "$(dirname "$0")/.." || exit 1
: "${SH2_RUNS:?set SH2_RUNS to a folder for the results}"
: "${PINESY_HARNESS_IMAGES:?set PINESY_HARNESS_IMAGES to a folder for the clones of the SD card}"
seconds=$1; shift
one() {
    export SH2_RUNS=$SH2_RUNS/tour-$2 PINESY_HARNESS_IMAGES=$PINESY_HARNESS_IMAGES/tour-$2 SH2_AUTO=${SH2_SEED:-1} SH2_SECONDS=$1 SH2_LINES=2
    case $2 in over) export SH2_STAGE=0 SH2_LIVES=1;; end) export SH2_RECORD=26 SH2_STORY=1;; r*) export SH2_RECORD=${2#r};; *) export SH2_STAGE=$2;; esac
    test/run.sh play > "$SH2_RUNS.txt" 2>&1
    echo "== $2: $(grep -E '^(stages|frames|most)' "$SH2_RUNS.txt" | tr '\n' ' ')"
}
export -f one
mkdir -p "$SH2_RUNS"
printf '%s\n' "$@" | xargs -P 4 -I{} bash -c "one $seconds {}"
