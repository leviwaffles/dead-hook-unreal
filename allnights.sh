#!/bin/bash
# Every night (or those named), two at a time; results in .cache/nights.txt
cd "$(dirname "$0")"; : > .cache/nights.txt; echo ${@:-$(seq 45)} | tr ' ' '\n' | xargs -P ${P:-2} -I{} bash -c 'SLOT=$(( {} % 5 )) T=300 N=5 bash night.sh {} > .cache/n_{}.txt; cat .cache/n_{}.txt >> .cache/nights.txt'; sort -t' ' -k2n .cache/nights.txt | grep -v UnifiedError
