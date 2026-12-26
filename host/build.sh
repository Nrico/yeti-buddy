#!/bin/sh
# Writes host/moods.png, a picture of every mood.
cd "$(dirname "$0")" && T=$(mktemp -d) && /Library/Developer/CommandLineTools/usr/bin/clang++ -std=c++17 -O2 -isysroot "$(xcrun --show-sdk-path)" preview.cpp -o "$T/p" && "$T/p" > "$T/p.ppm" && python3 -c "import sys;from PIL import Image;i=Image.open(sys.argv[1]);i.resize((1224,816),0).save('moods.png')" "$T/p.ppm"
