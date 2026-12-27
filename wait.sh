#!/bin/bash
# Wait until the windowless editor answers
cd "$(dirname "$0")"; for i in $(seq 1 ${1:-110}); do sleep 1; netstat -ano | grep -q "127.0.0.1:${PORT:-8017} .*LISTEN" && { echo "ready after ${i}s"; exit; }; done; echo "not ready"; tail -5 .cache/editor.log
