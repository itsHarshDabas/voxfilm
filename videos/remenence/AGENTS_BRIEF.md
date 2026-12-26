# Brief for every agent on the REMENENCE trailer

You are part of a team making a 60-second cel-shaded anime movie trailer with Harsh's own VoxFilm path-tracing engine (repo at /home/user/voxfilm, branch remenence-trailer). The director (main session) integrates, renders and edits.

READ FIRST: /home/user/voxfilm/videos/remenence/SHOTLIST.md (timeline, exact frame counts, tech spec, owners), /home/user/voxfilm/README.md, engine/vf.h, kits/chars.h, kits/env.h, kits/env_kit.h, common/rem.h. Story/palette/characters: /mnt/project-files/teaser/direction.md sections 5, 6, 7.

Harsh's brief: cel-shaded anime style, VoxFilm with all the effects (GI, AO, ray tracing, fog shafts, bloom, DOF), must look phenomenal, like a professional movie trailer with cinematic cuts. His earlier complaint about a previous version: it looked like paper cut-outs with bad anatomy. So: strong lighting design (key/rim/practicals, fog shafts), cinematic camera (motivated moves, lens choice, shallow DOF on close-ups), clear silhouettes, and natural motion with eased, overlapping action (no stiff puppet moves; offset limbs, weight shifts, follow-through).

Shared machine rules (IMPORTANT — 4 CPU cores, 15 GB RAM, ~7 agents at once):
- Build: `cd /home/user/voxfilm/videos/remenence && JOBS=2 ./vbuild.sh <seq>` → bin/rem_<seq>. Only your own folder; engine core is prebuilt.
- Look checks: `./render.sh <seq> <SHOT> check t=1.0` (640x268, 2 threads) → renders/check_*.png; open it with the Read tool to look at it. Use `mid` (1280x536, 4 threads) only to measure the final per-frame cost a few times. Never run two renders at once. Never render full sequences/mp4s (the director does final renders).
- Budget: ≤ 10 s per frame at `mid`/final settings (1280x536 aa=6). Scenes < 3 GB RAM. Do not use buildStreet (8 GB). Trim sets to what the camera sees.
- Do NOT edit engine/, kits/, or other agents' folders. Do NOT git commit/push (the director does). Do not touch /mnt/project-files except where your task says.
- Files on /mnt/project-files: network mount; never search the whole folder; files > 100 MB don't sync.
- Use `nice`. Keep test renders small. Don't leave background processes running when you finish.

Report back at the end (your final message goes to the director): what you built, file paths, per-shot measured cost (s/frame at mid), anything left undone or risky, and the check PNG paths that best show each shot.
