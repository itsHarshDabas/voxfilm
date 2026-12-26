# VOXFILM

A path-traced renderer for animated videos in a dense, high-detail voxel style, plus reusable sets and characters. A video is a set of shots written in C++. The program renders each shot to PNG frames or an MP4.

![Starter shot: a villager beside a barrel at night](docs/hello.png)

## Quick start

Needs Ubuntu 24.04 (or WSL2 with it) on an x86-64 CPU with AVX2. AVX-512 is used when present. An NVIDIA RTX card is optional, see [GPU rendering](#gpu-rendering-experimental).

```bash
./setup.sh                                          # Embree 4, ffmpeg, Open Image Denoise 2.3.3
./build.sh template bin/hello                       # about a minute the first time
./bin/hello HELLO t=1 w=540 out=hello.png           # one still
./bin/hello HELLO preset=preview mp4=hello.mp4      # quick motion check
./bin/hello HELLO preset=final mp4=hello_final.mp4  # 1080x1920
```

### Windows

The engine also builds natively in an [MSYS2](https://www.msys2.org) UCRT64 shell. The first video's final shots were partly rendered this way, using its own build script; `build.sh` here uses the same compiler flags but has not been run on Windows yet.

```bash
pacman -S mingw-w64-ucrt-x86_64-{gcc,embree,openimagedenoise,ffmpeg}
./build.sh template bin/hello.exe
```

## Start a new video

Copy `template/` somewhere else and keep that video's shots there:

```bash
cp -r template ~/my_video
./build.sh ~/my_video bin/my_video
./bin/my_video                                      # with no shot name, lists the shots
```

Each shot is a `RegShot{id, seconds, build, animate}`. `build` creates everything once. `animate(scene, t)` moves instances, lights and the camera. It must depend only on `t`, because frames are also rendered out of order and in chunks. Meshes cannot change after `build`.

## What is in here

| Path | Contents |
|---|---|
| `engine/vf.h` | The scene API: math, meshes, materials, lights, fog, camera, post, shots. Read this first. |
| `engine/core_*.cpp` | Path tracing, shadow maps and fog, temporal filtering, denoising, post |
| `engine/avx512_compat.h` | Runs the 16-wide code on CPUs without AVX-512 |
| `engine/win_compat.*` | Windows stand-ins for POSIX calls |
| `kits/env*` | Block and prop library; ready-made street, bedroom, cave mouth and cave interior sets |
| `kits/chars*` | Poseable villagers and the "Listener" monster (with arm and leg IK) |
| `template/` | A small commented shot to copy |
| `examples/` | Test shots for the engine, blocks and props: `./build.sh && ./bin/render` |
| `tests/smoke.sh` | Builds the template and renders a few low-resolution frames |

The engine does multi-bounce global illumination, soft area-light shadows, extra ambient occlusion, volumetric fog with light shafts, depth of field, motion blur and bloom. Textures are procedural functions evaluated at each hit; there are no image files.

`kits/env.h` lists the set builders and `kits/chars.h` the character controls. Props are placed by name with `envk::Kit::put`; the names are in the `Reg` lines of `kits/env_blocks.cpp` and `kits/env_props.cpp`.

## Options

Pass options as `key=value`. The full list is at the top of `engine/core.cpp`.

| Option | Meaning |
|---|---|
| `t=1.5` | Time of a still, in seconds |
| `f0=0 f1=47` | Frame range (24 fps) |
| `w=1080 h=1920` | Size; height defaults to 16:9 portrait. For landscape use `w=1920 h=1080`. |
| `preset=preview\|final` | Speed or quality |
| `spp= aa= bounces=` | Samples and light bounces |
| `mp4=x.mp4` or `dir=frames` | Video or PNG frames |
| `gpu=auto\|0\|1\|emu` | Card if usable, CPU, card or stop, GPU code run on the CPU for tests |
| `style=cel\|real` | Override the look a shot asks for |
| `v=2` | Timings |

Long shots can be split into frame ranges and rendered separately, with no warm-up frames.

## GPU rendering (experimental)

This has only been checked in emulation so far, not on a real card. To try it with an RTX card and driver 570 or newer:

```bash
./setup_gpu.sh                                      # OptiX headers and compiler, into third/
./build.sh template bin/hello                       # build again
./bin/hello HELLO t=1 gpu=1 out=hello.png           # gpu=1 stops with the reason if the card cannot be used
```

After that, `gpu=auto` (the default) uses the card whenever it can start on it and otherwise says why and uses the CPU. If the card fails in the middle of a render, it rebuilds the shot and finishes on the CPU; with `gpu=1` it stops instead. `gpu=0` always uses the CPU. A build made without `setup_gpu.sh` only uses the CPU. Depth of field, motion blur, bloom and grading still run on the CPU.

## Cel shading

![The same renderer in cel mode](docs/cel.png)

Set `S.cel.on = true` in a shot's `build()` for flat tones, hard shadow edges and ink outlines, or try it on any shot with `style=cel`. `style=real` turns it off again. The settings are in `struct Cel` in `engine/vf.h`:

| Setting | Meaning |
|---|---|
| `bands` | Lit tones above the shadow tone. 1 or 2 for a daylight cartoon look, 3 for lamp light that fades in steps |
| `shadow`, `key` | Colour left in shadow, brightness of the lit tone |
| `line`, `crease`, `ink` | Outline width in pixels at 1080 across, strength of lines on inner folds, ink colour |
| `detail` | Relief and texture smaller than this many blocks is smoothed away |
| `gi` | Soft bounced light on top of the flat tones. 0 is the flattest and fastest, and skips the denoiser |

Bands and lines are computed exactly instead of being cut from noisy light, so they do not flicker. Cel frames have no film grain, and no motion blur unless you pass `mblur=1`. A material can switch its lines off with `s.ink = 0`, as the grass and leaves here do. The ink lines take many extra rays: dense voxel sets render several times slower on the CPU than in the realistic look. `examples/cel_test.cpp` has two shots, `CELDAY` and `CELNIGHT`.

## Limits

- Large sets need memory: a full street still used 8.5 GB at 360x640. Do not run two at once on a 16 GB machine.
- The frame rate is fixed at 24 fps (`FPS` in `engine/vf.h`).
- Binaries are built for the machine they are compiled on, so rebuild on each machine. `ARCH=alderlake ./build.sh ...` makes one for CPUs without AVX-512.
- There is no sound, narration or subtitle tooling here.

## Credits

Ray tracing uses [Embree](https://github.com/RenderKit/embree) and denoising uses [Open Image Denoise](https://github.com/RenderKit/oidn). `setup.sh` installs both; neither is included in this repo.

## Licence

[MIT](LICENSE)
