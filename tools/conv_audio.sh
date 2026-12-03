#!/bin/sh
# Convert game audio to compact iOS-6 friendly formats: long (>=10s) -> AAC m4a 48k stereo, short -> IMA4 caf 22.05k mono.
SRC=${1:-raw/res/raw}; OUT=${2:-build/audio}
mkdir -p "$OUT"
for f in "$SRC"/s[0-9][0-9][0-9][0-9].*; do
  b=$(basename "$f"); n=${b%.*}
  d=$(ffprobe -v error -show_entries format=duration -of csv=p=0 "$f")
  if [ "$(echo "$d >= 10" | bc -l)" = "1" ]; then
    ffmpeg -v error -y -i "$f" -ac 2 -ar 44100 -c:a aac -b:a 48k "$OUT/$n.m4a"
  else
    ffmpeg -v error -y -i "$f" -ac 1 -ar 22050 -c:a adpcm_ima_qt "$OUT/$n.caf"
  fi
done
