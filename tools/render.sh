#!/bin/sh
# Re-renders every image into the repo root. Needs gcc and Python with numpy + opencv-python.
# Takes roughly 10-15 minutes on two CPU cores.
set -e
cd "$(dirname "$0")"
gcc -O3 -march=native -ffast-math render.c -o render -lm -lpthread
./render pk 300 360 300;     python3 develop.py pk 300 360 1.05 90
./render wood 1400 260 1;    python3 develop.py wood 1400 260 1 82
./render picks 1600 560 200; python3 develop.py picks 1600 560 1.6 86
for s in hero macro dice neck; do
  ./render $s 1600 900 380;  python3 develop.py $s 1600 900 1 86
done
mv ./*.jpg pk.png ..
rm -f ./*.raw pk.a render
