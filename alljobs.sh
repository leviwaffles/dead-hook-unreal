#!/bin/bash
# Every Free Roam job once
cd "$(dirname "$0")"; : > .cache/jobs.txt; L="${@:-tow order chop insurance rip protection hijack armored getaway bank race fight courier scam smuggle money}"; i=0; for j in $L; do echo "$((i++%4)) $j"; done | xargs -P ${P:-2} -L1 bash -c 'SLOT=$0 TAG=job_$1 T=300 N=6 bash night.sh 0 -Job=$1 -Own -Cash=9000 > .cache/n_job_$1.txt; cat .cache/n_job_$1.txt >> .cache/jobs.txt'; grep -v Unified .cache/jobs.txt
