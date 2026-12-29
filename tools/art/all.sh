#!/bin/sh
# Paints every picture and writes the palettes and the masks. PYTHON has Pillow.
cd "$(dirname "$0")/../.." || exit 1
P=${PYTHON:-python3}
set -e
"$P" tools/art/sprites.py
"$P" tools/art/scene.py
"$P" tools/masks.py palette sprites art/hero/up0.png
"$P" tools/masks.py palette common art/places/arena1.png
for n in arena1 arena2 arena3 stage; do "$P" tools/masks.py palette $n art/places/$n.png; done
"$P" tools/masks.py palette winner art/winner/waits.png
"$P" tools/masks.py palette loading art/loading/screen.png
"$P" tools/masks.py make
"$P" tools/masks.py check
