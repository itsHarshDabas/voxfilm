# WOODS sequence: T12–T19 (owner: woods agent, Opus)

Build: `cd videos/remenence && JOBS=2 ./vbuild.sh woods` → `bin/rem_woods`. Shots: `T12 T13 T14 T15 T16 T17 T18 T19`. The durations match SHOTLIST.md exactly (2.0 / 1.5 / 3.0 / 2.0 / 2.0 / 1.5 / 3.0 / 1.0 s = 48/36/72/48/48/36/72/24 frames).
Look checks: `./render.sh woods T18 check t=1.8`. Contact sheet helper: `woods/sheet.sh T18 0.5 1.2 2.0` → `renders/wsheet_T18.png` (renders one frame at a time).

## Files
* `woods.h` / `woods_set.cpp`: the shared night-forest set, `wd::buildWoods(S, WoodsOpt)`.
  * The trunks are smooth lofted meshes with a gentle root flare and buttresses, plus swept branches with sub-branches. There are 8 variants, scattered on a jittered grid. `keep(x,z)` trims the set to what the camera sees, and `clear` makes clearings.
  * Optional canopy clumps (off in every shot: the canopy killed the moon shafts).
  * The ground is one big disc with a procedural soil, moss and litter material, covered by merged leaf patches (about 520 leaves per 2.6 m patch, vertex colours, no ink lines). There are also bushes.
  * Helpers:
    * `addHeroTrunk`: the big flattened old tree that the T14 shadow falls on.
    * `addLog`.
    * `addMoonDisc`: a smooth emissive moon with maria and limb darkening, for T17.
    * `addShaft`: a spot-light "moon shaft" with a volumetric cone.
    * `addLeaves` / `fallXf`: individual fluttering leaves.
    * `bendTree`: rigid tilt of a tree away from a point, pivoting at its base.
    * `shake`: smooth noise for handheld camera moves.
* `woods_mats.h`: the set's materials (`wdm::bark`, `ground`, `leaf`, `foliage`, `moon`, `hot`, `mist`). They are GPU-registered with `VF_MATERIAL`.
* `woods_shots.cpp`: the shots, one namespace each.
* Debug env knobs used only during look-dev: `PILE PILP PILV` (lookdev pillar strands) and `COLE COLP COLV` (T18 column emit, rim power and veins). The defaults are the approved values.

## Shots (cost = `render.sh woods <SHOT> mid t=…`, 1280×536 aa=6 spp=6, 4 threads, measured once each while the machine was shared at load ≈1–2. Peak RAM was < 0.9 GB for every shot.)

| Shot | What it shows | Camera | mid s/frame | Best check PNGs |
|---|---|---|---|---|
| T12 2.0 s | Claire sprints left→right through the night woods. Foreground trunks wipe past the lens (parallax), moon shafts slant through the fog behind him, and a cool rim light follows him. | Side tracking dolly that slowly overtakes him, with handheld bob, 30° lens, DOF on Claire. He glances back over his shoulder at 0.9–1.55 s. | 6.0 (t=1.0) | `renders/check_T12_0.7.png`, `wsheet_T12.png` (older set colours) |
| T13 1.5 s | Claire skids to a stop and pants (the run cycle blends into a pant pose, with a weight dip). The host stands far off between two trunks with red pinpoint eyes under an overhead moon spot. | Over-the-shoulder push-in that settles. **Rack focus** from Claire (1.6 m) to the host (≈15 m) at 0.62–1.12 s, with a slight zoom from 34° to 25°. | 5.6 (t=1.2) | `renders/check_T13_1.45.png`, `check_T13_0.5.png`, `wsheet_T13.png` |
| T14 3.0 s | Low angle. The soaked host (C_HOST_SOAKED, red eyes) takes two slow steps out of the dark into a low "moon shaft" (a spot light behind camera right), then stands too still while his smile widens. His shadow falls on a huge flattened trunk behind him. From 1.4 s a shadow-only Astrek (`demonShadowOnly`) grows from 0.47× to 1.0× right behind him, so the shadow becomes a towering horned figure raising long claws. | Low (0.3 m) slow push-in, 46° to 42°. | 4.8 (t=2.5) | `renders/check_T14_2.95.png`, `check_T14_2.5.png`, `wsheet_T14.png` |
| T15 2.0 s | ECU of the host. The side key splits his face into light and shadow. Red slit eyes glow (eyeGlow ramps up), the grin widens and opens to show teeth ("delicious"), and the head tilts slowly. | Slow push from 0.6 m to 0.33 m, 30° lens, aperture 0.004 (shallow), slight roll. | 4.0 (t=1.5) | `renders/check_T15_1.9.png`, `wsheet_T15.png` |
| T16 2.0 s | Claire sprints straight at the camera. In the deep background the host thrusts his arm out, and 4 tendrils (black with a violet edge) pour from his hand, drop to the ground and whip along it in serpentine waves (tip speed ≈ 20 m/s). At 1.08 s they snap round his ankles: his legs are yanked back, his arms brace, and he pitches forward and **slams** face down at 1.40 s. Leaves kick up, and he is dragged back 0.55 m. | Low (0.4 m) camera dollying back ahead of him with handheld shake. A shake and dip on impact. | 5.4 (t=1.5) | `renders/check_T16_1.2.png`, `check_T16_1.7.png`, `wsheet_T16.png` |
| T17 1.5 s | Wide silhouette: Claire is hoisted 4 m up by tendrils, arms flung up, flailing, against a **huge full moon**. The moon is a smooth emissive disc 300 m away with an angular radius of 0.082 rad, about 50 % of frame height. The host stands small at bottom left with his arm raised, red eyes, and tendrils run from his hand. Trunks frame the moon on both sides. There is a "stretch" squeeze at 1.05–1.25 s for the edit's impact frames at 1.2 s. | 19° long lens from 18.5 m, slow lateral drift and tilt. | 3.1 (t=1.2) | `renders/check_T17_1.2.png`, `wsheet_T17.png` |
| T18 3.0 s **HERO** | 0–1.0 s: high angle on Claire (C_CLAIRE_TORN) lying in the moonlit leaves. Falling leaves decelerate and **freeze mid-air** (0.5–0.85 s). The fog freezes too (the wind offset is held), the camera creeps in, and a black pool spreads under him. 1.0 s: **eruption**. Three counter-rotating real-scale darkness columns (black core, crimson rim and crawling crimson veins) shoot up 34 m in about 0.36 s and swell. The lookdev pillar spiral strands, 10 crimson root tendrils racing out along the ground, a crimson shock ring, 800 embers and the frozen leaves (plus 220 ground leaves) all blast outward. Trees within 18 m **bend away** on a lagged, overshooting spring. Four shadow-mapped crimson lights behind the column throw red shafts through the trunks, and the column silhouettes black against red fog. Saturation goes from 0.62 to 1.0 and there is an exposure flash. | Top-down/high angle, then **blown back and craned up** with a strong decaying shake, 44° widening to 60°, tilting up the column. | 8.2 (t=1.8), 8.5 (t=2.2), 7.8 (t=1.4) | `renders/mid_T18_2.2.png` (hero frame), `check_T18_0.6.png` (pre), `wsheet_T18.png` |
| T19 1.0 s | ECU of Claire lying in the leaves, eyes closed. At 0.30 s the eyes **snap open** (lids 0.97→0 in about 1.5 frames) as red demon slit irises, with a crimson side light and low embers. | **Snap zoom** 19°→10.5° (0.30–0.46 s, ease-out) plus an impact shake, aperture 0.005. | 4.5 (t=0.6) | `renders/check_T19_0.7.png`, `wsheet_T19.png` |

Overview of the best frames: `renders/woods_overview.png`.

## Notes / known issues
* Every shot is cel shaded with GI (`look(L_WOODS_NIGHT)`, tweaked per shot), AO, fog with shadow-mapped shafts, bloom and DOF.
  * Fog shafts come from the K_MOON sun light plus a few `addShaft` spot lights.
  * The canopy is off: trunk shadows make the shafts.
* T16: seen from the low camera, the ground-hugging tendrils read only moderately until they reach the ankles, where the wrap reads as violet coils. Raising the camera or adding speed lines in the edit would sell the "whip".
* T14: the Astrek shadow now reads as a tall horned figure with raised claws behind and left of the host, but it is not a crisp profile silhouette.
* T14/T15: the lookdev wet-suit material gives harsh white highlight stripes on the soaked suit (C_HOST_SOAKED, lookdev material, not changed).
* T18: in the close frames (1.1–1.4 s) the lookdev pillar's spiral strands show as chains of spindle segments.
* Not done: the breath vapour in T12.
* Only stills were rendered. No sequences were rendered, as the brief asked, so temporal stability is unchecked. In particular, embers loop inside their boxes and a few may pop at the loop wrap.
