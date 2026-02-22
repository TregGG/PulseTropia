# PulseTropia

PulseTropia is a realtime OpenGL terrain visualizer driven by live FFT analysis of a playing audio track.

- Rendering: OpenGL + X11
- Audio playback: SDL2 (expects **mono, 16-bit PCM WAV**)
- FFT: KISS FFT (vendored in `external/kissfft/`)

## Quick start (Linux)

### 1) Install dependencies

On Debian/Ubuntu:

```bash
sudo apt update
sudo apt install -y build-essential libsdl2-dev libgl1-mesa-dev libx11-dev
```

### 2) Build the visualizer

```bash
make
```

This produces the `client` executable.

### 3) Provide audio (do not commit it)

This repo intentionally ignores `data/*.wav` because the audio files may not be redistributable.

PulseTropia loads audio from:

- `data/music.wav` (hardcoded in `ZoneClass`)

You have two easy options:

#### Option A: Use the included `audio_compiler` tool (MP3 → WAV)

Build it:

```bash
make audio_compiler
```

Convert an MP3 into the required format:

```bash
./audio_compiler /path/to/song.mp3
```

That generates `data/music.wav` (44.1kHz, mono, 16-bit PCM).

#### Option B: Use ffmpeg

```bash
ffmpeg -i /path/to/song.mp3 -ac 1 -ar 44100 -c:a pcm_s16le data/music.wav
```

### 4) Run

```bash
./client
```

## Configuration & customization

### Terrain config

Terrain settings are read from:

- `data/setup.txt`

By default it points at:

- `data/heightmap.bmp`

### Shaders

- Terrain shader: `terrain.vs` + `terrain.ps`
- Font shader: `font.vs` + `font.ps`

## Controls

- Arrow keys: move/turn
- `A` / `Z`: up / down
- `PageUp` / `PageDown`: look up / down

### Tuning the audio response

The FFT bands and terrain deformation logic live in `ZoneClass::Frame()`.
If you want different behavior, adjust the band ranges and scale constants there.

## Troubleshooting

- If you see `Error: WAV must be mono, 16-bit PCM.` regenerate `data/music.wav` using the compiler or ffmpeg command above.
- If you get SDL audio device errors, confirm SDL2 is installed and your system has an active audio output.
