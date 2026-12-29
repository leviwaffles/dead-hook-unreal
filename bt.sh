#!/bin/bash
# Build, and only when that worked run tests side by side: bt.sh "wreck -Only=0" "tow" ...  env T, SND
cd "$(dirname "$0")"; env -u T ./build.sh > .cache/build.out 2>&1; grep -E " error" .cache/build.out | cut -c1-300 | sort -u | head; grep Result .cache/build.out; grep -q "Result: Succeeded" .cache/build.out || exit 1
I=0; for A in "$@"; do I=$((I+1)); PORT=$((8020+I*2)) LOGTAG=b$I ./logic.sh $A > .cache/bt$I.txt 2>&1 & done; wait; I=0; for A in "$@"; do I=$((I+1)); echo "== $A"; grep -v "^DOG" .cache/bt$I.txt; done
