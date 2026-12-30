# Living Ink

An agent skill and CPU renderer for psychedelic 3D animation made entirely of moving brush strokes. Figures, scenery, and title cards paint themselves in, dry, and dissolve against a dark background.

![Two spiral-faced figures standing before a glowing arch, drawn in colored brush strokes](docs/preview.jpg)

## Requirements

- macOS or Linux
- Python 3.9 or newer
- A C++17 compiler: clang++ (Xcode Command Line Tools on macOS) or g++ (build tools on Linux)
- ffmpeg with libx264
- NumPy and Pillow, only for painted text cards and custom motion conversion
- SciPy, optional, for faster text-card preparation

No GPU or API key is required.

## Install

Clone the repository and install the optional Python dependencies:

```bash
git clone https://github.com/oh-ashen-one/living-ink-animation.git
cd living-ink-animation
python3 -m pip install -r requirements.txt
```

To install it as an agent skill, copy the whole folder into your agent's skills directory under the name `living-ink`. Choose the directory your agent uses:

```bash
# Claude Code
mkdir -p ~/.claude/skills
cp -R . ~/.claude/skills/living-ink

# Agents that read ~/.agents/skills
mkdir -p ~/.agents/skills
cp -R . ~/.agents/skills/living-ink

# Codex
mkdir -p ~/.codex/skills
cp -R . ~/.codex/skills/living-ink
```

Then ask the agent, for example: "Use the living-ink skill to make a five-second shot of a figure walking through a painted forest."

## Usage

```bash
python3 render.py --list

# Five-second 1080p video
python3 render.py starter out/starter.mp4

# A quick preview
python3 render.py moongate out/preview.mp4 --width 960 --height 540 --end 2

# A still image
python3 render.py wedding out/wedding.jpg --start 3

# A painted title card
python3 render.py time out/title.mp4 --text "Hello world" --tone 12
```

The renderer compiles automatically on first use and rebuilds when the source changes. Output paths are relative to the current working directory. Set `CXX` to use a specific compiler. See `python3 render.py --help` for all options.

## Make your own scenes

[SKILL.md](SKILL.md) describes the style and the drawing functions. Add new scenes in [src/template.h](src/template.h).

## Use different motion

Five motion-capture tracks are included. To replace one with another CMU-style BVH capture:

```bash
python3 convert_motion.py path/to/motion.bvh --track 1 --output-dir custom-motion
python3 render.py starter out/custom.mp4 --motion-dir custom-motion
```

The converter expects the joint names and initial T-pose of Bruce Hahne's BVH conversion of the CMU database. When the input ends, the figure holds its last pose.

## License and credits

The code is released under the [MIT License](LICENSE). The motion data retains its original terms; see [film/CREDITS.md](film/CREDITS.md).
