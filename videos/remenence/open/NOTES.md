# OPEN sequence (T01, T02, T07, T08)

Code: `open.cpp`, `open_mats.h`. Build: `cd videos/remenence && JOBS=2 ./vbuild.sh open` -> `bin/rem_open`.
Render: `./render.sh open <SHOT> final`. Scenes use about 0.7-0.85 GB RAM.

| Shot | Frames | Content | Cost at mid (1280x536 aa=6, 4 threads, other agents running) | Check PNG (renders/) |
|---|---|---|---|---|
| T01 | 48 | Black, the candle fades up, slow push-in. Bed left, long table with candle, violet window right, seated big demon and standing Astrek. Eyes light at 1.2-1.7 s. | 4.9 s; 10-12 s at load average 6.6 | check_T01_1.9, mid_T01_1.9 |
| T02 | 84 | Push to Astrek's widening grin while Astrek leans down and reaches. Fingers close on the flame at 3.2-3.3 s; eyes and teeth linger for a moment; frames 81-83 are pure black. | 4.1-6.6 s; 11.4 s at load average 6.6 | check_T02_3.0, mid_T02_3.0 |
| T07 | 60 | Office man walks, stops, drops the briefcase (0.8 s, bounces and topples), gasps, knees hit (1.58 s, camera shake), palms catch him, ink pool, droplets, ribbons and strands climb his legs. | 8.2-8.8 s; 10.8 s at load average 6.6. Test of f40-47 at preset=final: 3 s/frame once the temporal window is filled | check_T07_2.2, mid_T07_2.2 |
| T08 | 36 | ECU eyes: pupils pinpoint (0.1-0.66 s), red bloom with slit pupils (0.8-1.13 s), tremble, sweat beads, shallow DOF. | 5.1-7.0 s | check_T08_1.45, mid_T08_1.45 |

Notes for the director / edit
- T07 has a street-lamp flicker at 0.8 s (case leaves the hand) and 1.6 s (knees hit): good sync points for SFX. Case hits the ground at about 1.2 s.
- T08 removes the host's glasses (they cross the eyes in the ECU). It should pass on the hard cut from T07 (glasses on).
- Only teaser-local materials were added (`openm::` in open_mats.h); nothing in engine/, kits/ or common/ was edited.
- Demon and ink materials are re-pointed after `addDemon` / `addInkPour` (matte, no glossy highlights); rising ink streams use this folder's own ribbon mesh.
