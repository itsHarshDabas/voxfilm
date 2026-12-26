# HOME sequence (T21-T28) - bin/rem_home

Files: `home.cpp` (shots), `set.h` (house/porch/street/police car/pistol), `home_mats.h` (floorboards, tiles, wallpaper, siding, ground).
Build: `JOBS=2 ./vbuild.sh home`. Final: `./render.sh home <SHOT> final` (add `mblur=1` where marked).

| Shot | Frames | mblur=1 | mid still, s/frame (spp 6) | Check PNG (renders/) |
|---|---|---|---|---|
| T21 wall shadow -> monster-Claire | 48 | no | 4.3 | check_T21_1.9.png |
| T22 teacup shatters | 24 | no | 4.6 | check_T22_0.96.png |
| T23 door, two officers | 48 | optional | 6.0 | check_T23_1.3.png |
| T24 Claire CU | 60 | no | 5.8 | check_T24_2.3.png |
| T25 flashlight, pool, hand | 36 | no | 8.7 | check_T25_1.4.png |
| T26 officers draw | 24 | YES | 12.4 | check_T26_0.96.png |
| T27 premonition | 36 | YES | 9.0 | check_T27_0.9.png |
| T28 window dive | 48 | YES | 6.4 | check_T28_0.85.png, check_T28_1.25.png |

Contact sheet: renders/home_sheet.png. Mid stills: renders/mid_T2x_*.png (other agents were rendering while measuring).
Final preset (the real render path), measured on short chunks: T26 ~3-6 s/frame, T27 ~2.2, T28 ~2.2 after a ~30 s warm-up per shot; peak RAM < 0.9 GB.
324 frames, estimated 20-30 min in total for this sequence.

## Sync points (seconds inside the shot) for edit / audio
- T21: shadow starts twisting 0.35, monster unfolds 0.82-1.55, jaw opens 1.3-1.75.
- T22: cup hits the floor at 0.34. Last frame keeps the debris (cut to black after it).
- T23: latch 0.0-0.14 (police light round the door edge), door swings 0.14-1.0.
- T24: blink at 1.55, smile grows 0.7-2.0.
- T25: beam reaches the pool 0.55, creeps to the fingers 0.66-1.08, holds.
- T26: hands to holsters 0.0-0.2, draw 0.22-0.48 (officer 2 is .07 later), camera hit 0.46. Last frame (23) is the glass-crack plate.
- T27: burst 0.06-0.6, camera push accelerates to 1.5.
- T28: pane bursts at 0.0 (slow motion until 0.9), lands 1.08, pushes off 1.35-1.55, runs.

## Depends on common/ internals
T25 shows only actor parts 8/10/12 (right forearm, hand, fingers); T27 scales demon parts 1-4, 8, 9 (chest, head, jaw) and
retunes the `remm::cracks` material in its own scene. If lookdev reorders the rigs, check these two shots.
