#!/usr/bin/env python3
"""Render Living Ink scenes to MP4 or still images on macOS or Linux."""
import argparse
import hashlib
import math
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
BUILD = ROOT / ".build"


def compile_renderer(new):
    BUILD.mkdir(exist_ok=True)
    name = "living-ink-main" if new else "living-ink-extra"
    out = BUILD / name
    sources = sorted(p for p in (ROOT / "src").iterdir() if p.is_file())
    default = "clang++" if shutil.which("clang++") else "g++"
    cxx = os.environ.get("CXX", default)
    h = hashlib.sha256(cxx.encode())
    for p in sources:
        h.update(p.name.encode())
        h.update(p.read_bytes())
    stamp = BUILD / (name + ".sha256")
    digest = h.hexdigest()
    if out.exists() and stamp.exists() and stamp.read_text() == digest:
        return out
    if not shutil.which(cxx):
        sys.exit("No C++ compiler found. Install clang++ or g++ with C++17 support.")
    cmd = [cxx, "-std=c++17", "-O3", "-ffast-math", "-pthread", "-w"]
    if new:
        cmd.append("-DNEWSC")
    tmp = BUILD / (name + f".{os.getpid()}.tmp")
    cmd += ["-o", str(tmp), str(ROOT / "src" / "main.cpp")]
    print(f"Building {name}...", file=sys.stderr)
    try:
        subprocess.run(cmd, check=True)
        os.replace(tmp, out)
        stamp.write_text(digest)
    except subprocess.CalledProcessError:
        tmp.unlink(missing_ok=True)
        sys.exit("Build failed.")
    return out


def scenes(binary):
    r = subprocess.run([str(binary)], check=True, capture_output=True, text=True)
    result = {}
    for line in r.stdout.splitlines():
        parts = line.split()
        if len(parts) == 2:
            result[parts[0]] = float(parts[1])
    return result


def distance(mask, np):
    """Approximate Euclidean distance to the nearest False pixel."""
    try:
        from scipy.ndimage import distance_transform_edt
        return distance_transform_edt(mask).astype(np.float32)
    except ImportError:
        pass
    h, w = mask.shape
    x = np.arange(w, dtype=np.int32)[None, :]
    feature = ~mask
    left = np.maximum.accumulate(np.where(feature, x, -10000), axis=1)
    right = np.minimum.accumulate(np.where(feature, x, 10000)[:, ::-1], axis=1)[:, ::-1]
    horizontal = np.minimum(x - left, right - x).astype(np.float32)
    sq = horizontal * horizontal
    radius = 64
    best = np.minimum(sq, np.float32(radius * radius))
    for dy in range(1, radius):
        d2 = np.float32(dy * dy)
        np.minimum(best[dy:], sq[:-dy] + d2, out=best[dy:])
        np.minimum(best[:-dy], sq[dy:] + d2, out=best[:-dy])
    return np.sqrt(best)


def make_text(text, font_path, path):
    try:
        import numpy as np
        from PIL import Image, ImageDraw, ImageFont
    except ImportError:
        sys.exit("Text cards need NumPy and Pillow: python3 -m pip install numpy pillow")
    candidates = [font_path] if font_path else []
    if not font_path:
        candidates += [
            "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
            "/System/Library/Fonts/Helvetica.ttc",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
            "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
            "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf",
        ]
        if shutil.which("fc-match"):
            match = subprocess.run(["fc-match", "-f", "%{file}", "sans:bold"],
                                   capture_output=True, text=True).stdout.strip()
            if match:
                candidates.append(match)
    chosen = next((p for p in candidates if p and Path(p).is_file()), None)
    if not chosen:
        sys.exit("No font found. Pass a font file with --font.")
    lines = text.replace("\\n", "\n").split("\n")
    if not any(line.strip() for line in lines) or len(lines) > 4:
        sys.exit("Provide one to four lines of text.")
    W, H = 1280, 720

    def layout(size):
        font = ImageFont.truetype(chosen, size)
        boxes = [font.getbbox(line or " ") for line in lines]
        gap = max(2, int(size * .18))
        heights = [b[3] - b[1] for b in boxes]
        width = max(b[2] - b[0] for b in boxes)
        height = sum(heights) + gap * (len(lines) - 1)
        return font, boxes, gap, heights, width, height

    lo, hi = 4, 600
    while lo < hi:
        mid = (lo + hi + 1) // 2
        _, _, _, _, width, height = layout(mid)
        if width <= W * .84 and height <= H * .72:
            lo = mid
        else:
            hi = mid - 1
    font, boxes, gap, heights, _, height = layout(lo)
    im = Image.new("L", (W, H), 0)
    draw = ImageDraw.Draw(im)
    y = (H - height) / 2
    for line, box, lh in zip(lines, boxes, heights):
        draw.text(((W - (box[2] - box[0])) / 2 - box[0], y - box[1]), line, 255, font=font)
        y += lh + gap
    mask = np.asarray(im) > 127
    if not mask.any():
        sys.exit("The selected font did not draw any characters.")
    signed = (distance(~mask, np) - distance(mask, np)) * (2 / H)
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    signed[1::2, 1::2].astype("<f4").tofile(path)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("scene", nargs="?", default="starter", help="scene name (see --list)")
    p.add_argument("output", nargs="?", help="output .mp4, .png, or .jpg")
    p.add_argument("--list", action="store_true", help="list scenes and their durations")
    p.add_argument("--width", type=int, default=1920)
    p.add_argument("--height", type=int, default=1080)
    p.add_argument("--fps", type=int, default=30)
    p.add_argument("--start", type=float, default=None, help="start time in seconds")
    p.add_argument("--end", type=float, default=None, help="end time in seconds")
    p.add_argument("--threads", type=int, default=min(os.cpu_count() or 4, 14))
    p.add_argument("--motion-dir", type=Path, help="directory containing film/m1.bin ... film/m5.bin")
    p.add_argument("--text", help="render a painted text card")
    p.add_argument("--font", help="font file for a text card")
    p.add_argument("--tone", type=int, default=9, help="text card sky, 0=morning to 19=night")
    a = p.parse_args()

    if a.text is not None and a.scene == "starter":
        a.scene = "time"
    if a.scene == "time" and a.text is None and not a.list:
        a.text = "Once upon\na time"

    main_bin = compile_renderer(True)
    available = scenes(main_bin)
    binary = main_bin
    if a.list:
        extra = scenes(compile_renderer(False))
        for group in (available, extra):
            for name, duration in group.items():
                print(f"{name:14} {duration:g}s")
        return
    if a.scene not in available:
        binary = compile_renderer(False)
        available = scenes(binary)
    if a.scene not in available:
        p.error(f"unknown scene {a.scene!r}; use --list")

    if a.width < 64 or a.height < 64 or a.width % 4 or a.height % 4:
        p.error("width and height must be at least 64 and divisible by 4")
    if a.fps < 1 or a.threads < 1 or a.threads > 256:
        p.error("fps and threads must be positive (threads at most 256)")
    if not 0 <= a.tone <= 19:
        p.error("--tone must be between 0 and 19")
    output = Path(a.output or f"out/{a.scene}.mp4").expanduser().resolve()
    suffix = output.suffix.lower()
    if suffix not in (".mp4", ".png", ".jpg", ".jpeg"):
        p.error("output must end in .mp4, .png, .jpg, or .jpeg")
    still = suffix != ".mp4"
    start = a.start if a.start is not None else (min(1.0, available[a.scene] / 2) if still else 0.0)
    end = start + 1 / a.fps if still else (a.end if a.end is not None else available[a.scene])
    if not (math.isfinite(start) and math.isfinite(end)) or start < 0 or end <= start:
        p.error("require 0 <= start < end")
    if round(end * a.fps) <= round(start * a.fps):
        p.error("the selected interval contains no frames")
    ffmpeg = shutil.which("ffmpeg")
    if not ffmpeg:
        sys.exit("ffmpeg not found. Install ffmpeg and try again.")

    data = (a.motion_dir or ROOT).expanduser().resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="living-ink-") as td:
        td = Path(td)
        env = os.environ.copy()
        env["INKDIR"] = str(data)
        if a.scene == "time":
            (td / "film").mkdir()
            for i in range(1, 6):
                (td / "film" / f"m{i}.bin").symlink_to(data / "film" / f"m{i}.bin")
            make_text(a.text, a.font, td / "times" / f"{a.tone}.sdf")
            env["INKDIR"] = str(td)
            env["INKTIME"] = str(a.tone)
        temp_out = output.with_name(output.stem + f".{os.getpid()}.partial" + suffix)
        render = [str(binary), a.scene, str(a.width), str(a.height), str(a.fps),
                  str(start), str(end), str(a.threads)]
        enc = [ffmpeg, "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24",
               "-s", f"{a.width}x{a.height}", "-r", str(a.fps), "-i", "-"]
        if still:
            enc += ["-frames:v", "1"]
            if suffix in (".jpg", ".jpeg"):
                enc += ["-q:v", "2"]
        else:
            enc += ["-vf", "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p",
                    "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709",
                    "-c:v", "libx264", "-preset", "fast", "-crf", "16",
                    "-movflags", "+faststart"]
        enc.append(str(temp_out))
        proc = None
        try:
            proc = subprocess.Popen(render, env=env, stdout=subprocess.PIPE)
            result = subprocess.run(enc, stdin=proc.stdout)
            proc.stdout.close()
            code = proc.wait()
            if code or result.returncode or not temp_out.exists():
                sys.exit("Rendering failed.")
            os.replace(temp_out, output)
        finally:
            if proc is not None and proc.poll() is None:
                proc.kill()
                proc.wait()
            temp_out.unlink(missing_ok=True)
    print(output)


if __name__ == "__main__":
    main()
