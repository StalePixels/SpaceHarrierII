#!/bin/bash
# The rules against the original: compare.sh STAGE KEYS_FILE [PASSES] [RECORD]. Needs build/reference.
cd "$(dirname "$0")/../.." || exit 1
D="${SH2_ORIGINALS:?set SH2_ORIGINALS to the folder of the two disk images}"
A=("$D/Space Harrier 2 - Side A.dsk" "$D/Space Harrier 2 - Side B.dsk" "$2")
n=${3:-1500}; name="stage$1-${4:+record$4-}$(basename "$2" .txt)"; o=build/reference/cmp-$name
build/reference/original "${A[@]}" $((n * 7)) "$1" $4 | sed -E 's/frames [0-9]+ //' | head -"$n" > "$o.a"
build/reference/rules "${A[@]}" "$n" "$1" $4 > "$o.b"
python3 test/reference/same.py "$name" "$o.a" "$o.b"; r=$?
[ $r = 0 ] && rm "$o.a" "$o.b"
exit $r
