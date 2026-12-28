# Optional film production

The browser app and code lab run without this directory. This pipeline assembles 30 chapters of 18 seconds each at 720 × 1280, 30 fps. The large video and audio inputs are separate from the source distribution.

## Inputs

Place these under this directory before running the script.

- `AeroFlow-Paaru-3D.mp4` — the original 252-second vertical airport cut at 30 fps, 720 × 1280, with the airfield below the header.
- `audio/00.wav` through `audio/29.wav` — 18 seconds each, indexed by source chapter ID before the rearrangement in `order`.
- `audio/score.wav` — 96 seconds of stereo background audio. Use audio you own or have permission to use.

Use signed 16-bit PCM at 48 kHz for all WAV files. The mix includes edits specific to the original narration. Review the time slices in makeaudio.py before using a replacement recording.

## Render on Linux

Install FFmpeg with libx264, ffprobe, EGL with OpenGL support, DejaVu fonts, Inter, Node.js and Python 3. Set INTER_BOLD to the path of the Inter bold TTF for the header, or leave it unset for DejaVu Sans Bold.

```sh
npm ci
python -m pip install numpy pillow moderngl glcontext
bash render.sh
```

Run in a working copy with room for intermediate video. Rerunning replaces generated segments and the final export.

1. `makeaudio.py` mixes the sound and writes chapter metadata. The file `order` controls the playback sequence.
2. `head.py` draws the chapter headers and Paaru heart. `grade` adjusts the airfield lighting and splits the source into 14 clips.
3. `composite` adds headers. `jet.py` renders the opening and closing aircraft shots with ModernGL.
4. `study` pipes frames from `lab.cjs` into FFmpeg. Each set of three lines in `lessons` supplies one animated chapter.
5. `finish.py` checks 540 frames per segment, combines the streams into `AeroFlow-Paaru-Cinema.mp4`, verifies 16,200 frames and reports pixel counts in the name and heart regions. Inspect the output visually as well.
