# LOOKDEV NOTES — how to use `common/rem.h` (cast, demons, looks, FX)

Owner: lookdev agent. Working examples of everything below: `lookdev/ld.cpp` (shots `LD_CAST`, `LD_FACE`, `LD_LOOKS`, `LD_DEMONS`, `LD_FX`).
Build/test as usual (`JOBS=2 ./vbuild.sh <seq>`). Everything in `rem.h` that existed in the first stub still exists with the same signature.

## 1. What changed vs. the stub (read this first)

* **Characters are smooth cel-shaded anime figures, not the blocky villager.** They use the same `PersonPose`
  (same fields, same sign conventions, same root = ground point between the feet, facing +Z, its left = +X) but **anime proportions**:
  longer legs (hip joint 0.86 m), small head (centre at 1.607 m × scale), slim shoulders.
* **Use `rem::actorJoint(actor, pose, "name", t)` for every attachment / camera target**, not `personJoint(a.p, ...)`.
  `a.p` is a hidden villager kept only so old code compiles; its joints are in the wrong places for the anime body.
  Names: `head eyes eyeL eyeR mouth top chest neck pelvis handL handR wristL wristR gripL gripR footL footR shoulderL shoulderR elbowL elbowR kneeL kneeR`.
  Returned frames are orthonormal (scale removed); `.T` is the world position, `.Z` = forward (face/chest normal).
* **`PersonPose` default lids are 1 = CLOSED** (villager convention). Set `lidL = lidR = .1f` (open), `0` = wide, `1` = closed.
* All FX that glow at their silhouette (tendrils, ink pour, pillar) read the camera from `S.cam` when posed:
  **set `S.cam` first, then call the pose functions** in `animate()` (otherwise the rim glow is computed for last frame's camera).

## 2. Looks — `rem::look(S, L_xxx)` at the END of build()

Sets `S.cel` (cel on, GI 0.5–0.65, 2–3 bands, ink 3.4 px@1080, detail 0.03), `S.env` (sky, fog + shafts, stars/moon) and `S.post` (bloom, vignette, grade, no grain). Tweak after the call.

| Look | What it sets | Lights to add (`rem::addLamp`) |
|---|---|---|
| `L_UNDERWORLD` | maroon shadows, black-maroon sky, warm hazy fog 0.055, 3 bands, bloom .18, heavy vignette | `K_CANDLE` (power 1 ≈ lights 1.5 m), optional `K_RIM_COOL` behind silhouettes |
| `L_CARNIVAL_DUSK` | indigo→magenta/orange sky (zenith #2B2D6E, horizon pink-orange), purple shadows, light pink fog, bloom .20 | `K_BULB` (no shadow map, cheap: use many), `K_RIM_WARM`, `K_FILL_COOL` |
| `L_STREET_SODIUM` | green-grey shadows, desaturated grade (sat .78, green lift), amber fog | `K_SODIUM` on a pole (~4 m high) |
| `L_WOODS_NIGHT` | blue shadows, fog 0.05 with forward scattering = moon shafts through trunks, stars, visible moon disc (`S.env.moonDir`!) | `K_MOON` (sun light): pass `dir` = direction light travels, set `S.env.moonDir = -dir` so the disc matches |
| `L_HOME_NIGHT` | cool blue shadows, warm dust fog 0.014, 3 bands | `K_LAMP` (warm practical), `K_MOON` weak through windows |
| `L_POLICE_NIGHT` | night blue, fog 0.045 for siren beams, bloom .22 | `K_SIREN_RED` + `K_SIREN_BLUE` animated with `rem::sirens(S, r, b, barPos, t)`; put the bar BEHIND the subjects (backlight) — a siren between camera and subject blooms out |
| `L_PREMONITION` | red duotone: `cel.sat = 0` (all albedo grey) + display-space `post.gain = #FF2A3D`, `post.lift = #0A0000`, contrast 1.28, chroma split .6, thick ink 4.4 | white/neutral lights only (any colour turns into red anyway). Red eyes / emissive glows stay red-hot. Edit adds the rest. |

`rem::glowBoost(L)` returns a suggested multiplier for FX glow per look.

Cel tips: (1) a point light close to a big flat wall draws hard concentric rings (cel bands): keep practicals ≥ 2 m from large flat walls or break the wall up with props. (2) Fog shafts need a light with `volume > 0` and `shadowMap = true` (all addLamp kinds except BULB/FILL/EMBER). (3) Rim lights behind characters give the anime edge light; `K_RIM_WARM/COOL` have `volume = 0` (no fog cost).

## 3. Cast — `rem::addActor(S, C_xxx, seed)` / `rem::poseActor(S, a, pose, t, redEyes)`

| Cast | Height | Look | Props (slot → default) |
|---|---|---|---|
| `C_CLAIRE` | 1.74 m | messy black hair, fringe over the LEFT brow, cowlick, grey-blue anime eyes, oversized mustard hoodie (hood rolled on the back, white drawstrings, kangaroo pocket, ribbed hem/cuffs), dark jeans, white sneakers | — |
| `C_CLAIRE_TORN` | 1.74 m | same, hoodie hem torn/jagged + dark-red stains (front, right sleeve) | — |
| `C_FRIEND` | 1.88 m (sc 1.08) | brown skin, buzz cut, teal bomber (ribbed collar/hem, zip, white tee), charcoal trousers | `X_CAP` backwards cream cap with teal logo (on) |
| `C_HOST` | 1.79 m | grey suit, white shirt, loosened navy tie, side-parted greying hair | `X_GLASSES` (on), `X_BRIEFCASE` in LEFT hand (on) |
| `C_HOST_SOAKED` | 1.79 m | suit soaked dark red-brown (glossy wet), no glasses | `X_DRAPE` dark-red glossy drape over LEFT shoulder (on), briefcase off |
| `C_GRANDMA` | 1.50 m (sc .86) | grey bun, lavender cardigan, cream blouse, long skirt | `X_GLASSES` round (on), `X_TEACUP` in RIGHT hand (on) |
| `C_OFFICER1` | 1.81 m | navy uniform, pockets, badge, duty belt + holster, police cap, grey mustache, older | `X_CAP` police cap (on), `X_PISTOL` RIGHT hand (off = holstered) |
| `C_OFFICER2` | 1.74 m | navy uniform, young | `X_CAP`, `X_PISTOL` (off), `X_FLASHLIGHT` LEFT hand (on) + real `L_SPOT` (`a.spot`) that follows the hand, beam along the fingers (`a.flashOn`, `a.flashPower`) |
| `C_CROWD` | 1.65–1.92 m | random carnival-goer by seed: tee/hoodie/bomber, jeans/shorts/skirt/trousers, 6 hair styles, 6 skin tones, some caps | — |

Per-actor controls (set before `poseActor`): `a.show[X_...]` (prop visibility), `a.smile` (−1..1), `a.wide` (0..1, the host's too-wide grin),
`a.pupil` (1 normal, **0.25 = pinpoint for T08**, 1.4 dilated), `a.eyeGlow` (multiplies the red), `a.flashOn/flashPower`.
`poseActor(..., redEyes)`: 0 = normal eyes, 1 = **demon eyes: red iris, slit pupil, glowing (blooms)**. Fade it 0→1 over ~8 frames for the "eyes bloom red" beats.

Pose fields that matter for the anime body: `lidL/lidR`, `gazeX/gazeY` (±1 moves the iris inside the eye; +X = its left), `brow` (−1 angry … +1.4 terrified),
`mouth` (0 closed line … 1 wide open with teeth), plus all body angles. Hands: `fingersL/R` 0.12 relaxed … 1.4 fist; `wrist*`.
Holding props: props sit in `gripL/gripR` (centre of the fist; frame Y = along the fingers, Z = thumb side). Close the fingers (`fingers ≈ 1.1`) when holding.
Pistol aim: extend the arm forward (`armR.x ≈ 1.45`, `elbowR ≈ .1`) — the barrel follows the fingers. Two-hand grip: bring the left hand to `actorJoint(a,p,"gripR")`.

Detached props (animate the instance yourself): `addCapProp` (origin = head centre it sat on; brim to −Z), `addBriefcaseProp` (origin = handle, case hangs down −Y), `addTeacupProp` (origin = base centre, rim up +Y), `addPistolProp`, `addFlashlightProp` (beam +Y).
Hide the worn one with `a.show[slot] = false` when the free prop takes over (cap falling T11, briefcase drop T07, teacup T22).

### Close-ups (T08 host eye, T19/T24 Claire eyes)
The eyes are procedural decals: infinitely sharp at any distance. Target `actorJoint(a,p,"eyeL"|"eyeR"|"eyes",t).T`; focus = distance to that point;
`S.cam.aperture` 0.004–0.008 at 0.3–0.6 m gives a nice shallow DOF. Lit irises read best with a key from the front-side; red eyes glow without light.
ECU recipe (T08): `a.pupil = lerp(1, .25, k1)` then `redEyes = smooth(...)` with bloom ≥ .15. Glasses rims (host) are thin ink lines in front of the eye.

## 4. Demons — `rem::addDemon(S, D_xxx)` / `rem::poseDemon(S, d, MonsterPose, t, eyeGlow)`

Same `MonsterPose` semantics/bone lengths as `vf::Monster` (pelvis 1.53 m at height=1, arms 1.6 m, legs 1.5 m): **set `handL/handR` (WORLD palm targets) every frame** (default is the world origin!), `handLdir/handRdir` (finger direction), `handLup/handRup` (back of hand), feet are ROOT-space.
* `D_ASTREK` — very tall (~3.6 m standing) thin near-black figure, two long horns sweeping back + small back spikes, very long clawed fingers, row of lit teeth (brightness = `grin`), red slit eyes (`eyeGlow`). Best as silhouette / shadow; backlight it.
* `D_BIG` — huge horned brute (sc 1.05, thick limbs, ram horns), orange-red eyes + glowing mouth. Seated example: `height=.42, spine.x=.35, footL=(.55,0,.95), footR=(-.55,0,.95), hands on knees` (see `lookdev/ld.cpp dpose`). Put a block under it.
* `D_MONSTER_CLAIRE` — black ink body with crimson glowing cracks (strength follows `eyeGlow`), Claire's spiky hair silhouette, split jaw with crimson mouth glow (`jaw` 0..1), mustard hoodie scraps on shoulders/back. Hunched pose: `height=.78, spine.x=.9, neck.x=-.35, head.x=-.55`.
* `demonJoint(d, pose, "head|eyes|mouth|chest|pelvis|palmL|palmR|tipL|tipR|shoulderL|shoulderR|hornL|hornR")`.
* Wall-shadow shots (T14 shadow grows into Astrek, T21 shadow becomes monster-Claire): `demonShadowOnly(S, d, true)` → invisible to camera, still casts shadows. Grow the shadow with the light position / root scale.

## 5. FX helpers (all rigid instances; costs are tiny unless noted)

| Helper | Use | Notes |
|---|---|---|
| `addTendrils(S,n,per,edge)` / `poseTendrils(S,T,curve,grow)` | Astrek arm unravelling (T16, violet `hex(0x3B1A5A)`), lifting Claire (T17) | curve(i,u,pos,radius) for strand i, u∈0..1 along it; internally per×3 tangent-stretched segments → smooth tube, black core + glowing silhouette + crawling veins. n·per·3 instances. |
| `addInkPour(S,centre,radius,edge,nBlobs)` / `poseInkPour(S,P,amount,t)` | T07 ink pouring UP from the asphalt | amount 0→.3 glossy black pool spreads, →1 rising streams + swelling mounds with violet edge |
| `addEmbers(S,n,lo,hi,col,glow)` / `poseEmbers(S,E,t,amount)` | T18 crimson darkness embers, candles | loops inside box lo..hi; `E.speed` m/s |
| `addPillar(S,base,radius,height,edge)` / `posePillar(S,P,erupt,t)` | T18 HERO darkness pillar (crimson default) | 3 counter-rotating billowing columns + spiral strands; erupt 0..1 (eased). Add `addEmbers` + a red `K_EMBER`/`K_SPOT_WARM` light at the base for GI spill. |
| `addShards(S,n,centre,size,kind)` / `poseShards(S,Z,tSinceImpact,floorY,slowmo)` | T10 bottle (kind 0 green glass), T22 teacup (kind 1 white/blue ceramic), T28 window (kind 0, pass tint) | hidden while t<0; ballistic + spin, lands flat on floorY; slowmo 0.2–0.5 for slow motion |
| `addDrops(S,n,from,dir,speed,spread,col)` / `poseDrops(S,D,t,floorY)` | clean teardrop blood/ink drops (`hex(0x8A0F18)`) | stretch along velocity, flat splat on the floor |
| `addPool(S,centre,radius,col)` | T11 dark-red pool (cap lands in it), T25 floor liquid | glossy flat disc: scale x/z of the instance to spread |

## 6. Measured costs (this machine, 4 threads, 1280×536 aa=6 spp=6 stills)

* `LD_LOOKS` woods (2 actors, 14 trunks, fog shafts): **2.0 s/frame**; underworld (candle, embers): 2.4 s.
* `LD_CAST` (10 actors): 2.7 s. `LD_FX` (all FX at once): 2.6 s.
* One actor ≈ 60k triangles, ~25 instances, ~20 materials. 30 crowd actors ≈ 1.8M tris, still cheap to trace; build time < 1 s each.
* Cel ink lines dominate cost on dense voxel sets, not on these smooth characters.

## Motion helpers (rem_motion.cpp), added in phase 2
Each helper returns a PersonPose whose root holds only the gait bob and sway. Place the character with `p.root = translate(pos)*rotY(yaw)*p.root;`, then override any fields you need.
- `idlePose(t, seed, energy)`: breathing, a slow weight shift, head drift, blinks and eye saccades.
- `walkPose(phase, speed, t, seed)`: one phase cycle is two steps. Advance the root by `phase*walkStride(speed)` so the feet don't slide. A stroll is about 0.55 cycles/s, a brisk walk 0.9.
- `runPose(phase, effort, t, seed)`: run at about 1.4 cycles/s; distance per cycle is `runStride(effort)`. It has arm pump, knee lift, a forward lean and an open mouth.
- `blinkLid(t, seed, open)`: a natural blink track. `lerpPose(a, b, k)` blends two poses; ease k yourself.
- Test shot: LD_MOTION (env SIDE=1, CAMX, CAMD).

## Ink pour v2
The ink is now glossy black, with lofted rising streams, bubbling mounds and an irregular pool. Only the edges glow, using the new `remm::inkRim` material. Test shot: LD_INK (env AMT, CRIM=1 for crimson). Cost is 1.4 s/frame at 960x402 aa=5.
