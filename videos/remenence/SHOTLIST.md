# REMENENCE — 60-second cel-shaded VoxFilm trailer

Director: main session. This file is the single source of truth for timing and shot content. Story background: `/mnt/project-files/teaser/direction.md` (sections 5 palette, 6 gore rules, 7 characters, 8 old shot list). Canon: 18A is real (he lies, police find the body, he escapes through a window); the monster attack is ONLY a red-duotone premonition.

Harsh's brief: "Cel Shaded Anime Style using my custom VoxFilm engine with all sorts of effects like GI, AO, RT. It should look phenomenal, just a minute long. It should look like a professional movie trailer with cinematic cuts."

## Tech spec

- Engine: VoxFilm (this repo). Shots are C++ `RegShot`s. Cel shading ON in every shot (`rem::look()`), with GI (`S.cel.gi` > 0), AO, volumetric fog + light shafts, bloom, depth of field. Ray-traced shadows/reflections come from the path tracer.
- Final render: `render.sh <seq> <SHOT> final` = 1280×536 (2.39:1 active area), aa=6, preset final, 24 fps. The edit upscales to 1920×804 and adds 138 px letterbox bars → 1920×1080.
- **Render budget: ≤ 10 s per frame** at final settings using all 4 cores (measure with `mid`). The whole trailer must render in ≈ 4 hours on this 4-core CPU machine. Heavy sets must be trimmed to what the camera sees.
- Machine is SHARED by ~7 agents: 4 cores, 15 GB RAM, no GPU. Build with `JOBS=2 ./vbuild.sh <seq>`. Look checks with `render.sh <seq> <SHOT> check t=…` (640×268, 2 threads). Use `mid` (1280×536) sparingly. Never run more than one render at a time per agent. Keep scenes < 3 GB RAM (do NOT use `buildStreet`, it takes 8 GB).
- Frame counts are exact. `RegShot{"T07", 2.5, build, animate}` → 60 frames. `animate` must be a pure function of t.
- Cinematic language: motivated camera moves (slow push-ins, dolly, crane, handheld only in action/horror beats), shallow DOF on close-ups (`S.cam.aperture`, `focus`), strong silhouettes and rim light, practical light sources in frame, fog shafts. Every shot has motion (camera or subject); no static holds.
- Gore (direction.md section 6): nothing explicit. Silhouettes, shadows, cutaway objects, flat red, impact frames.

## Characters (`common/rem.h`, lookdev agent owns)

Claire (17, slim, messy black hair, mustard hoodie, dark jeans, white sneakers; grey-blue eyes, red glowing when demonic) · Friend (taller, brown skin, buzz cut, teal bomber, backwards cream cap) · Host (office man, 40s, grey suit, navy tie, glasses, briefcase; red pupils after possession; soaked dark suit in the woods) · Astrek true form (thin, tall, long horns, very long fingers, lit teeth, red eyes — silhouette/shadow) · Big demon (huge seated horned brute) · Grandma (small, grey bun, lavender cardigan, teacup) · Officers (navy uniforms, caps; Officer 2 has the flashlight) · Monster-Claire (ink skin, crimson cracks, split jaw, hoodie scraps — shadow / duotone silhouette only).

## Timeline (60.0 s = 1440 frames)

| Shot | In–Out (s) | Frames | Seq / owner | Content |
|---|---|---|---|---|
| T01 | 0.0–2.0 | 48 | open | Underworld room, black → one candle fades up, slow push-in: bed, window, long table, two silhouettes. |
| T02 | 2.0–5.5 | 84 | open | Two-shot: big demon seated, Astrek standing; only red eyes and lit teeth read. Slow push to Astrek's grin. Candle pinched out at 5.4 → black. |
| — | 5.5–6.0 | 12 | edit | Black. |
| T03 | 6.0–9.0 | 72 | carnival | Dusk wide: hill road down to the carnival in the valley, Ferris wheel turning, string lights, Claire + friend walking (small, backs to camera). Crane down / truck. Card "ONE WEEK A YEAR." |
| T04 | 9.0–10.5 | 36 | carnival | Ferris wheel gondola: Claire + friend laughing, lights below, gondola sways. |
| T05 | 10.5–12.0 | 36 | carnival | Ring toss: friend throws wildly, Claire doubles over laughing. Bulbs, warm bokeh. |
| T06 | 12.0–13.0 | 24 | carnival | Carousel spinning, camera whips into a fast pan (motion blur on: `mblur=1`), ends on the whip. |
| T07 | 13.0–15.5 | 60 | open | Street outside the carnival fence, sodium lamp. Office man drops the briefcase, falls to his knees; black ink pours UP from the asphalt around him (violet edge glow). |
| T08 | 15.5–17.0 | 36 | open | ECU his eye(s): pupils pinpoint, then bloom red and glow. |
| T09 | 17.0–19.0 | 48 | carnival | Bottle booth OTS Claire aiming cork rifle, friend cheering; deep background in soft focus: the man walking through the crowd, two red pinpoints. |
| T10 | 19.0–20.5 | 36 | carnival | ECU bottle shattering in slow motion, shards catching bulb light. |
| — | 20.5–20.75 | 6 | edit | Impact frames (inverted ×3, flat red ×1, black ×2). |
| T11 | 20.75–22.5 | 42 | carnival | The friend's cream cap falls spinning in slow motion and lands in a dark red pool, bulbs reflected. Crowd legs scatter. |
| T12 | 22.5–24.5 | 48 | woods | Claire runs through night woods, tracking/parallax trunks, moonlight shafts in fog, breath. |
| T13 | 24.5–26.0 | 36 | woods | Claire stops; a figure stands between distant trees in a moon shaft. ("HEY!") |
| T14 | 26.0–29.0 | 72 | woods | Low angle: the host steps into moonlight, soaked dark suit, red eyes; his shadow on the trunk behind grows into Astrek's horned silhouette. ("My name is Astrek." / "A demon of the underworld.") |
| T15 | 29.0–31.0 | 48 | woods | ECU slow push into his smile and red eyes. ("Your friend was… delicious.") |
| T16 | 31.0–33.0 | 48 | woods | Claire runs; Astrek's arm unravels into black tendrils with violet glow that whip along the ground and snap round his ankles; he slams down. |
| T17 | 33.0–34.5 | 36 | woods | Wide silhouette against the huge full moon: Claire lifted by tendrils. (Edit adds impact frames + red splash across the moon at 34.2, then black to 35.0.) |
| T18 | 35.0–38.0 | 72 | woods | HERO: top-down/low on Claire in leaves; leaves freeze mid-air, then a pillar of black darkness with crimson edge glow and embers erupts, trees bend away, camera pushes back and cranes up. Best FX in the trailer. |
| T19 | 38.0–39.0 | 24 | woods | ECU Claire's eyes snap open: red glow. |
| — | 39.0–41.0 | 48 | edit | Card on black: "SOMETHING CAME BACK WITH HIM." |
| T21 | 41.0–43.0 | 48 | home | Night hallway, warm kitchen light at the end: on the wall his shadow twists and stretches into monster-Claire. ("Claire? Is that you, sweetheart?") |
| T22 | 43.0–44.0 | 24 | home | Slow-mo: white teacup with blue rim hits the kitchen floor and shatters. Hard cut to black at 44.0. |
| — | 44.0–44.5 | 12 | edit | Black. |
| T23 | 44.5–46.5 | 48 | home | Front door opens: two officers on the porch backlit by red/blue police lights sweeping through fog. |
| T24 | 46.5–49.0 | 60 | home | CU Claire in the doorway, calm, faint smile, eyes faintly red. ("A dog got in… I had to kill it.") Slow push. |
| T25 | 49.0–50.5 | 36 | home | Officer 2's flashlight beam slides across the dark dining room floor: dark liquid, then still fingers at the edge of the light. |
| T26 | 50.5–51.5 | 24 | home | From behind Claire: both officers draw, gun barrels sharp in DOF. ("DON'T MOVE!") Last frame is reused for the glass crack. |
| T27 | 51.5–53.0 | 36 | home | PREMONITION (`rem::L_PREMONITION` red duotone + edit post): monster-Claire bursts up in silhouette over the officers, police lights strobing. |
| — | 53.0–53.5 | 12 | edit | Vision cracks like glass over T26's last frame (normal colour) — reality. |
| T28 | 53.5–55.5 | 48 | home | He dives through the side window: slow-motion glass in police light, exterior low angle, lands in a crouch and runs. |
| — | 55.5–58.5 | 72 | edit | Title: "REMENENCE" bleeding out of black ink with crimson edge, glitch slice; "COMING SOON". |
| — | 58.5–60.0 | 36 | edit | Sting: black, two red slit pupils open, snap to black on the last heartbeat. |

Rendered frames: 1230. Edit-only frames: 210.

## Sequences, owners, folders

| Seq folder | Owner | Shots |
|---|---|---|
| `common/` | lookdev (Opus) | `rem.h` looks, cast, demons, tendrils/ink FX |
| `open/` | Sonnet | T01, T02, T07, T08 (underworld room, street outside the fence) |
| `carnival/` | Sonnet | T03, T04, T05, T06, T09, T10, T11 |
| `woods/` | Opus | T12–T19 |
| `home/` | Sonnet | T21–T28 (house interior/porch, police) |
| `edit/` | Sonnet | cards, impact frames, title, sting, premonition post + glass crack, upscale/letterbox, final assembly |
| `audio/` | Sonnet | 60 s trailer score, SFX, VO placement, mix to −14 LUFS |

Output: rendered shots in `renders/<SHOT>.mp4`; final in `/mnt/project-files/teaser/vox/`.
