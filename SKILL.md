---
name: living-ink
description: Create psychedelic 3D animations and still images made entirely of moving brush strokes using the included C++ renderer. Use when asked for Living Ink, a brush-stroke animation style, spiral-faced ink figures, or scenes that paint themselves in over a dark background.
license: MIT
---

# Living Ink

Living Ink is a renderer and a visual style for stroke-based, painterly animation. It runs on the CPU and does not need a video-generation service.

Run the commands below from the directory containing this file. See [README.md](README.md) for installation.

## Workflow

1. Render a reference still: `python3 render.py wedding out/wedding.jpg --start 3`. Look at it before changing the style.
2. List the included shots with `python3 render.py --list`. Reuse a shot or copy `d_starter` from [src/template.h](src/template.h).
3. Write a short shot list: one action, one setting, and one camera move per shot. Use different scenes and angles between cuts.
4. Render a low-resolution video: `python3 render.py starter out/preview.mp4 --width 960 --height 540 --start 0 --end 2`.
5. Watch the motion, then render the final shot at 1920x1080 and 30 fps: `python3 render.py starter out/final.mp4`.
6. Combine finished shots with plain cuts in a video editor. Add narration, music, and captions there.

## Rules of the look

- **Everything is a stroke.** Build people, objects, and scenery from individual brush strokes that follow the surface. Do not add solid 3D surfaces, stock models, or photo textures.
- **Nothing is still.** Each stroke is painted on, dries, erodes, and is replaced, usually within 0.6 to 3 seconds. Stagger these cycles. Do not animate by warping, zooming, or panning a still image.
- **Black fills most of the frame.** Use one strong light source and deep shadows. Put color where the light lands.
- **Palette:** violet, teal, magenta, orange, gold, cream, and near-black ink. The constants in `src/core.h` are `VIO`, `TEA`, `MAG`, `ORA`, `GOL`, `CRE`, and `INK`, in linear RGB. Additional colors are in `src/sc.h`.
- **The main figure:** tall and androgynous, with a rotating spiral for a face, a continuous body made of strokes, long fingers, and trailing afterimages. No realistic skin.
- **The gown follows the past.** Its ribbons run through the body's previous positions and whip around when the figure turns.
- **The world paints itself in.** Let scenery appear stroke by stroke. Add drifting dust, petals, embers, or illegible writing in the air.
- **Drive the main figures with motion capture.** Five converted tracks are included in `film/`. Use `convert_motion.py` to add another BVH capture.
- Keep readable text out of the artwork itself. For titles, use a separate painted text card. Avoid robots, circuits, sci-fi screens, and prompts that name an artist's style.

## Creating a scene

Open `src/template.h`, copy `d_starter`, and rename the copy. Place the new function directly below `d_starter`, inside an `#ifdef NEWSC` block. For example:

```cpp
#ifdef NEWSC
DR(d_my_scene){
 float t=S.t;
 Ctx c=S.at(0,.8f);
 Fig F=fig(1,0,{0,0,0});
 who(o,F,t,0,t*1.4f,th,nth);
 grnd(o,S,ss(0,.8f,t)*5.f,8000,th,nth);
 dust(o,c,9990000,200,th,nth,VIO,GOL,.6f);
}
#endif
```

Register it inside `customScenes()`, in the matching `#ifdef NEWSC` branch:

```cpp
c.push_back(SC1(my_scene,5,MV,K(-.15f,3.6f,1.4f,1.1f,1.05f),K(.15f,3.1f,1.4f,1.1f,1.05f)));
```

`SC1(name, duration, lighting, start camera, end camera)` expects a function named `d_name`. Lighting presets are `MV` (violet), `MG` (magenta), `MB` (blue), and `MT` (teal).

A camera is `K(angle, distance, camera height, look-at height, focal multiplier)`. The angle is in radians. The camera looks toward a point on the vertical axis at the origin. Y is up, the floor is at y = 0, and a figure is roughly 1.8 units tall.

## Helpers

| Function | Use |
| --- | --- |
| `fig(m, dt, off, yaw, sc, look)` | Place a figure using motion track `m` (0 to 4), starting `dt` seconds into the track |
| `who(o, F, t, un, spin, th, nth, ...)` | Draw a figure; `un` goes from 0 (whole) to 1 (dissolved) |
| `grnd(o, S, radius, count, th, nth)` | Draw the swirling floor; radius is in scene units |
| `wr(o, S, visibility, count, th, nth)` | Draw illegible writing in the air |
| `arch(...)`, `ringK(...)`, `candle(...)` | Draw common environmental objects; see `src/sc.h` |
| `fall(...)`, `dust(...)`, `glowBall(...)` | Draw particles and glowing light |
| `sdfK`, `surfK`, `tubeK`, `freeK` | Lay strokes over signed-distance shapes, surfaces, tubes, or custom curves; see `src/kit.h` |
| `S.at(in0, in1, out0, out1)` | Set when an object paints itself in and when it comes apart |

Each drawing function is split across threads. Give every object its own `salt` so its random strokes do not repeat another object's pattern. Pass `th` and `nth` through to the helpers.

Look at the included scenes for working examples: `d_moongate` in `src/n1.h`, `d_boat` in `src/n3.h`, and `d_wedding` in `src/scenes.h`.

## File map

| File | Contents |
| --- | --- |
| `src/core.h` | Stroke lifecycle, dry-brush texture, colors, projection, fog |
| `src/being.h` | Motion tracks, body, fingers, spiral face, gown |
| `src/ground.h` | Floor and floating handwriting |
| `src/kit.h` | Tools for building objects and secondary characters from strokes |
| `src/sc.h` | Scene definitions and common scene helpers |
| `src/n1.h`, `n2.h`, `n3.h`, `scenes.h` | Included scenes |
| `src/n4.h` | Painted text cards |
| `src/template.h` | Starter scene and custom-scene registration |
| `src/main.cpp` | Camera, bloom, tone mapping, grain, output |

## Text cards

```bash
python3 render.py time out/title.mp4 --text "Chapter one" --tone 9
python3 render.py time out/time.jpg --text $'6:30\nAM' --tone 0
```

`--tone` runs from 0 (morning teal) through 19 (night). Keep cards short, around one to two seconds. Pass `--font /path/to/font.ttf` to choose a font you are allowed to use.

## Still-image prompt

When generating a concept image rather than rendering one:

> 16:9 cinematic frame. The whole world is made of thousands of visible handmade strokes: wet ink, dry brush, and scratched pigment, flowing along every surface. Psychedelic, slightly warped perspective, trailing afterimages. Deep black negative space with violet, electric teal, magenta, molten orange, and muted gold where a single strong light lands. A tall, abstract figure woven from flowing strokes has a rotating spiral for a face and a gown of trailing ribbons. No readable text, no logos, no robots, no circuit boards, no sci-fi interfaces.

To keep an image consistent with a rendered shot, attach a still rendered by this project as a style reference.

## Review

- Check the beginning, middle, and end of the shot.
- Confirm that strokes themselves move and are replaced, rather than the whole image sliding.
- Keep the background mostly dark and the subject readable.
- If a figure stops moving, its motion track has ended. Choose a smaller `dt`, use another track, or supply a longer capture.
- The camera compositions are designed for 16:9. Check framing carefully if you use another aspect ratio.
