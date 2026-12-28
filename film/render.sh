#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
test -f AeroFlow-Paaru-3D.mp4 || { echo 'Missing source film. See film/README.md.'; exit 1; }
python makeaudio.py
ffmpeg -v error -y -i master.wav -c:a aac -b:a 144k master.m4a
python head.py
bash grade
for i in {0..13}; do
  frames=$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "source$i.mp4")
  [[ "$frames" == 540 ]] || { echo "Check source segment $i ($frames frames)"; exit 1; }
  bash composite "$i"
done
for i in {14..29}; do bash study "$i"; done
python finish.py
