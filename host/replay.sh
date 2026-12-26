#!/bin/sh
# host/replay.sh <recording> [taught] [threshold factor]
cd "$(dirname "$0")" && c++ -O2 -std=c++17 replay.cpp -o /tmp/yeti-replay && /tmp/yeti-replay "$@"
