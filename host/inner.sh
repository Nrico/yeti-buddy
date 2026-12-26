#!/bin/sh
# host/inner.sh <folder>: draws his thoughts, acts and dreams there, and tests how often they come.
cd "$(dirname "$0")" && mkdir -p "$1" && T=$(mktemp -d) && /Library/Developer/CommandLineTools/usr/bin/clang++ -std=c++17 -O2 -Wall -isysroot "$(xcrun --show-sdk-path)" inner.cpp -o "$T/p" && "$T/p" "$1"
