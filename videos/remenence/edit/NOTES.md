# REMENENCE edit

## Run

    cd /home/user/voxfilm/videos/remenence
    nice python3 edit/assemble.py                 # -> edit/out/remenence_trailer.mp4 + edit/out/contact.png

A full assembly took 4 min 40 s at `nice -n 15` while the render queue was running (25 of the 28 shots were slates).
Run it after `renders/queue.log` shows ALLDONE. The run ends by printing the ffprobe frame count (must be 1440),
`PLACEHOLDERS:` (must be `none`) and any `SHORT SHOTS`.

Other modes:

    python3 edit/assemble.py --mux-only               # re-attach the audio to edit/out/picture.mp4
    python3 edit/assemble.py --frames 821,826,1276    # stills -> edit/test/f0821.png ...
    python3 edit/assemble.py --frames 650-660 --stills   # --stills: renders/mid_*.png stand in for missing shots (tests only)

## Inputs

* `renders/<SHOT>.mp4`: a missing or unreadable file becomes a slate with the shot ID. Extra frames are dropped,
  a short shot holds its last frame.
* `/mnt/project-files/teaser/vox/audio/remenence_trailer_audio.wav`: muxed as AAC 320k, padded or cut to 60 s.
* `/mnt/project-files/teaser/vox/audio/cues.md`: speech start and end are re-read on every run and override the
  `LINES` table at the top of `assemble.py` (12/12 lines matched on the current file). Subtitle text lives in `LINES`.

## What the edit does

* Shots: lanczos 1280x536 -> 1920x804, light luma unsharp, 138 px bars, vignette, 1.4% grain.
* `@impact` 20.5: two negatives and one positive of T10's last frame with punch-in, one #8A0F18, two black.
* T03: "ONE WEEK A YEAR." 6.8-8.8, lower left.
* T17 34.2: two hard black/white impact frames, then the red ink splash wipes across the moon; black 34.5-35.0.
* T27: red duotone, RGB split, ghost echo, heavy grain, bars close to 192 px over 6 frames and reopen.
* `@crack` 53.0: spiderweb cracks over T26's last frame, then the shards fall.
* `@title` 55.5: ink reveal, crimson edge, upward drips, glitch slice at 57.0, COMING SOON.
* `@sting` 58.5: slit eyes open at 58.9, black at 59.8.
* Cards at 26.3 / 27.8 / 29.3 replace subtitles.

## Check on the final renders (only slates or mid stills were available)

* T17 splash is aimed at a fixed moon position (`moon` in `splash_parts`, active-area x=1014 y=320); the black/white
  threshold is luma 105 (`t17_tail`).
* T14 card sits low over the host's legs; T15 card sits left of the face. Positions are in `LINES`.
* T27 duotone thresholds, T26 crack plate, T10 impact frames: look at them on the real frames.
* Real footage was seen for T01, T02 and T03 only.
