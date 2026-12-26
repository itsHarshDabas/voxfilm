# Carnival sequence (T03 T04 T05 T06 T09 T10 T11)

Build: `cd videos/remenence && JOBS=2 ./vbuild.sh carnival` -> `bin/rem_carnival`.
Files: `carn.h`, `set.cpp` (wheel, carousel, booth, tent, strings, crowd, arm solve), `shots_a.cpp` (T03-T06), `shots_b.cpp` (T09-T11), `carn_mats.h` (pool).

## Final render
    for s in T03 T04 T05 T09 T10 T11; do ./render.sh carnival $s final; done
    ./render.sh carnival T06 final mblur=1 shutter=1     # REQUIRED: the whip pan needs motion blur
Only T06 needs mblur.

## Shots
Cost = one `mid` still (1280x536 aa=6 spp=6, 4 threads) with other agents rendering (load 4-5). Peak RAM under 1 GB.
Check PNGs are in `../renders/`.

| Shot | Frames | Content | s/frame | Check PNG |
|---|---|---|---|---|
| T03 | 72 | Dusk valley: sunset disc, hills, road, Ferris wheel, carousel, tents; Claire and friend walk down, backs to camera. Crane down + truck. Sky left clear for the "ONE WEEK A YEAR." card. | 9.6 | check_T03_2.8.png |
| T04 | 36 | Gondola: both laughing, friend points at the lights, gondola and camera sway, wheel rim and bulbs behind, push-in. | 4.6 | check_T04_0.3.png |
| T05 | 36 | Ring toss seen from inside the booth: friend's two wild throws, Claire doubled over laughing, handheld, bokeh. | 6.7 | check_T05_0.85.png |
| T06 | 24 | Carousel spinning, whip pan from 0.46 s that ends mid-whip, with speed streaks. | 9.9 (without mblur) | check_T06_0.3.png |
| T09 | 48 | OTS Claire with cork rifle, friend cheering; the man walks in the crowd. Rack focus to him 0.8-1.2 s (red pinpoints, long-lens push), back at 1.62 s, shot fired at 1.82 s. | 7.1 | check_T09_0.3.png, check_T09_1.55.png |
| T10 | 36 | Macro: cork hits at 0.30 s (frame 7), bottle bursts in slow motion (wedges, shards, glints). | 4.5 | check_T10_0.6.png |
| T11 | 42 | Ground level: cap falls spinning, lands at 1.02 s (frame 24) in the dark red pool, bulbs reflected, splash and ripples, legs scatter. | 7.8 | check_T11_1.35.png |

## Sound cues (seconds from shot start)
T05 ring releases 0.34, 1.02. T09 shot 1.82. T10 impact 0.30. T11 cap lands 1.02.
