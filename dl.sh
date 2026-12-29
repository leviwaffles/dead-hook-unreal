#!/bin/bash
# What a test said, without the noise: dl.sh danny b1
cd "$(dirname "$0")"; grep -hE "ACT $1 (stage|no row|offers)|DANNY|SAY|exit|Assert|Fatal" .cache/act_$1$2.log | sed 's/.*Display: //' | cut -c1-${W:-420}
