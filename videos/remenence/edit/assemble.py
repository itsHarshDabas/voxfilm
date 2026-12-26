#!/usr/bin/env python3
"""REMENENCE 60 s trailer: picture assembly + audio mux.

    nice -n 15 python3 edit/assemble.py              # full cut -> edit/out/remenence_trailer.mp4 + contact.png
    python3 edit/assemble.py --mux-only              # only (re)attach the audio to the last picture
    python3 edit/assemble.py --frames 163,821,1350   # test stills -> edit/test/f0163.png ...
    add --stills to use renders/mid_<SHOT>*.png as stand-ins for shots that are not rendered yet (testing only)

The timeline is SHOTLIST.md: 1440 frames at 24 fps. Edit the LINES table below when the voice timings change.
"""
import argparse, glob, math, os, re, subprocess, sys
from functools import lru_cache
import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

# --------------------------------------------------------------------------------------------------------------
# SPOKEN LINES  (global seconds: speech start, speech end, style, text)   (times copied from vox/audio/cues.md; re-read from it on every run)
#   style "sub"  = subtitle at the bottom of the picture
#   style "card" = big kinetic serif card instead of a subtitle; *WORD* is drawn in demon red.
#                  extra fields: (centre x, centre y) on the 1920x1080 frame, font size
# --------------------------------------------------------------------------------------------------------------
LINES = [
    ( 0.50,  4.05, "sub",  "The veil thins when the carnival comes."),
    ( 4.10,  5.50, "sub",  "Then let me eat."),
    (24.90, 26.10, "sub",  "HEY!"),
    (26.30, 27.80, "card", "My name is *ASTREK*.",        (960, 845), 92),
    (27.80, 29.30, "card", "A demon of the underworld.",  (960, 850), 78),
    (29.30, 31.00, "card", "Your friend was…\ndelicious.", (470, 540), 92),
    (41.10, 43.00, "sub",  "Claire? Is that you, sweetheart?"),
    (44.62, 47.00, "sub",  "Evening. We had a report of screaming. Strange noises."),
    (47.02, 48.75, "sub",  "A dog got in. It tried to bite me."),
    (48.75, 49.95, "sub",  "…I had to kill it."),
    (50.48, 51.55, "sub",  "DON'T MOVE!"),
    (51.55, 53.00, "sub",  "I just killed my grandma. That's all."),
]

CUES = "/mnt/project-files/teaser/vox/audio/cues.md"   # when it exists, its times override the LINES times

FPS, TOTAL = 24, 1440
W, H, BAR = 1920, 1080, 138
AH = H - 2 * BAR                      # active picture 1920x804
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
RENDERS = os.path.join(ROOT, "renders")
OUT = os.path.join(HERE, "out")
FONTS = "/mnt/project-files/teaser/shared/fonts"
AUDIO = "/mnt/project-files/teaser/vox/audio/remenence_trailer_audio.wav"
FINAL = os.path.join(OUT, "remenence_trailer.mp4")
PICTURE = os.path.join(OUT, "picture.mp4")

# (id, frames) in cut order. Ids starting with "@" are made here.
CUT = [("T01", 48), ("T02", 84), ("@black1", 12), ("T03", 72), ("T04", 36), ("T05", 36), ("T06", 24),
       ("T07", 60), ("T08", 36), ("T09", 48), ("T10", 36), ("@impact", 6), ("T11", 42), ("T12", 48),
       ("T13", 36), ("T14", 72), ("T15", 48), ("T16", 48), ("T17", 36), ("@black2", 12), ("T18", 72),
       ("T19", 24), ("@card", 48), ("T21", 48), ("T22", 24), ("@black3", 12), ("T23", 48), ("T24", 60),
       ("T25", 36), ("T26", 24), ("T27", 36), ("@crack", 12), ("T28", 48), ("@title", 72), ("@sting", 36)]
def _words(s):
    return " " + " ".join(re.findall(r"[a-z0-9]+", s.lower().replace("'", "").replace("\u2019", ""))) + " "


def apply_cues():
    """Take speech start/end from cues.md for every LINES entry it names. A row is used only if it holds the line's
    words (starting the quoted text) and a decimal time within 2.5 s of the table time, so shot-local times are
    ignored. Lines with no matching row keep the table time."""
    if not os.path.exists(CUES):
        print("cues: NOT FOUND (", CUES, ") -> using the built-in LINES times")
        return
    rows = open(CUES, encoding="utf-8", errors="replace").read().splitlines()
    tpat = re.compile(r"(?<![\w.:])(?:(\d+):)?(\d{1,2}\.\d+)(?![\d.])")
    used = []
    for i, ln in enumerate(LINES):
        want = _words(ln[3].replace("*", ""))
        for row in rows:
            cells = [c for c in re.split(r"\||\t", row) if c.strip()]
            if not any(_words(c).startswith(want) for c in cells) and not re.search(
                    r"[\"\u201c]" + re.escape(ln[3].replace("*", "").split("\n")[0]), row, re.I):
                continue
            t = [int(m.group(1) or 0) * 60 + float(m.group(2)) for m in tpat.finditer(row)]
            start = next((j for j, v in enumerate(t) if abs(v - ln[0]) <= 2.5), None)
            if start is None:
                continue
            a = t[start]
            b = next((v + 0.25 for v in t[start + 1:] if a + 0.2 < v <= a + 7), a + (ln[1] - ln[0]))
            LINES[i] = (a, b) + tuple(ln[2:])
            used.append(i)
            break
    keep = [LINES[i][3].replace("\n", " ") for i in range(len(LINES)) if i not in used]
    print(f"cues: {len(used)}/{len(LINES)} line times taken from {CUES}")
    if keep:
        print("cues: built-in times kept for:", " | ".join(keep))


START = {}
_f = 0
for _id, _n in CUT:
    START[_id] = (_f, _n)
    _f += _n
assert _f == TOTAL, _f

PAPER = (244, 239, 230)
RED = (255, 42, 58)        # #FF2A3A
CRIMSON = (193, 18, 31)    # #C1121F
BLOOD = (138, 15, 24)      # #8A0F18
BLOOD_HI = (195, 32, 43)   # #C3202B


def font(name, size):
    return ImageFont.truetype(os.path.join(FONTS, name + ".ttf"), size)


def clamp(x, a=0.0, b=1.0):
    return max(a, min(b, x))


def ease(x):
    x = clamp(x)
    return x * x * (3 - 2 * x)


def blank():
    return np.zeros((AH, W, 3), np.uint8)


def black_frame():
    return np.zeros((H, W, 3), np.uint8)


# ------------------------------------------------------------------------------------------------ shot loading
USE_STILLS = False
MISSING, SHORT = set(), {}


@lru_cache(maxsize=2)
def load_shot(sid):
    """All frames of a rendered shot, upscaled to 1920x804 (lanczos + light luma unsharp), exactly n of them."""
    n = START[sid][1]
    path = os.path.join(RENDERS, sid + ".mp4")
    frames = []
    if os.path.exists(path) and os.path.getsize(path) > 0:
        vf = (f"scale={W}:{AH}:flags=lanczos,unsharp=5:5:0.45:5:5:0.0,"
              "scale=in_color_matrix=bt709:in_range=tv:flags=accurate_rnd+full_chroma_int,format=rgb24")
        p = subprocess.Popen(["ffmpeg", "-v", "error", "-threads", "1", "-i", path, "-vf", vf,
                              "-f", "rawvideo", "-pix_fmt", "rgb24", "-"],
                             stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        size = W * AH * 3
        while True:
            buf = p.stdout.read(size)
            if len(buf) < size:
                break
            if len(frames) < n:
                frames.append(np.frombuffer(buf, np.uint8).reshape(AH, W, 3))
        p.wait()
        if p.returncode != 0:          # unreadable or still being written by the render queue
            frames = []
    if not frames:
        MISSING.add(sid)
        return tuple([placeholder(sid)] * n)
    if len(frames) < n:
        SHORT[sid] = len(frames)
        frames += [frames[-1]] * (n - len(frames))
    return tuple(frames)


def placeholder(sid):
    if USE_STILLS:
        c = sorted(glob.glob(os.path.join(RENDERS, f"mid_{sid}_*.png"))) or \
            sorted(glob.glob(os.path.join(RENDERS, f"check_{sid}_*.png")))
        if c:
            im = Image.open(c[-1]).convert("RGB").resize((W, AH), Image.LANCZOS)
            return np.asarray(im)
    im = Image.new("RGB", (W, AH), (34, 32, 38))
    d = ImageDraw.Draw(im)
    d.rectangle([20, 20, W - 21, AH - 21], outline=(90, 84, 96), width=3)
    d.text((W / 2, AH / 2 - 30), sid, font=font("NotoSans-Bold", 180), fill=PAPER, anchor="mm")
    d.text((W / 2, AH / 2 + 110), "SHOT NOT RENDERED YET", font=font("NotoSans-Regular", 40),
           fill=(150, 140, 160), anchor="mm")
    return np.asarray(im)


# ------------------------------------------------------------------------------------------------ finishing
@lru_cache(maxsize=1)
def vignette():
    y, x = np.mgrid[0:AH, 0:W].astype(np.float32)
    r = np.sqrt(((x - W / 2) / (W / 2)) ** 2 + ((y - AH / 2) / (AH / 2)) ** 2) / math.sqrt(2)
    return (1.0 - 0.22 * np.clip((r - 0.30) / 0.70, 0, 1) ** 1.8).astype(np.float32)[..., None]


@lru_cache(maxsize=1)
def grain_bank():
    rng = np.random.default_rng(7)
    bank = []
    for _ in range(12):
        n = rng.standard_normal((AH * 2 // 3 + 2, W * 2 // 3 + 2)).astype(np.float32)
        im = Image.fromarray(n, mode="F").resize((W + 64, AH + 64), Image.BILINEAR)
        a = np.asarray(im, np.float32)
        bank.append(a / a.std())
    return bank


def add_grain(img, f, amount):
    """img float32 (h,w,3). amount = grain std as a fraction of full scale; weaker in pure blacks and whites."""
    rng = np.random.default_rng(1000 + f)
    g = grain_bank()[f % 12]
    oy, ox = rng.integers(0, 64, 2)
    g = g[oy:oy + img.shape[0], ox:ox + img.shape[1]]
    lum = img[..., 1] / 255.0
    w = 0.45 + 2.2 * lum * (1 - lum)
    img += (g * w * (amount * 255.0))[..., None]
    return img


def finish(img, f, grain=0.014):
    a = img.astype(np.float32) * vignette()
    add_grain(a, f, grain)
    return np.clip(a + 0.5, 0, 255).astype(np.uint8)


def boxed(active, bar=BAR):
    out = black_frame()
    out[BAR:BAR + AH] = active
    if bar > BAR:
        out[:bar] = 0
        out[H - bar:] = 0
    return out


# ------------------------------------------------------------------------------------------------ text helpers
def paste_rgba(frame, layer, xy, alpha=1.0):
    """Alpha-composite a PIL RGBA layer onto a numpy frame in place."""
    if alpha <= 0:
        return
    x, y = int(round(xy[0])), int(round(xy[1]))
    x0, y0 = max(x, 0), max(y, 0)
    x1, y1 = min(x + layer.width, frame.shape[1]), min(y + layer.height, frame.shape[0])
    if x1 <= x0 or y1 <= y0:
        return
    a = np.asarray(layer)[y0 - y:y1 - y, x0 - x:x1 - x].astype(np.float32)
    m = a[..., 3:] / 255.0 * alpha
    reg = frame[y0:y1, x0:x1].astype(np.float32)
    frame[y0:y1, x0:x1] = (reg + (a[..., :3] - reg) * m + 0.5).astype(np.uint8)


def tracked_width(text, fnt, track):
    return sum(fnt.getlength(c) for c in text) + track * (len(text) - 1)


def text_layer(lines, fnt, track=0.0, shadow=10, shadow_a=0.85, leading=1.25):
    """lines = list of lists of (text, rgb). Returns centred RGBA layer with a soft dark halo."""
    asc, desc = fnt.getmetrics()
    lh = int((asc + desc) * leading)
    widths = [tracked_width("".join(t for t, _ in ln), fnt, track) for ln in lines]
    pad = shadow * 4 + 8
    im = Image.new("RGBA", (int(max(widths)) + 2 * pad, lh * len(lines) + 2 * pad), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    for i, ln in enumerate(lines):
        x = (im.width - widths[i]) / 2
        for text, col in ln:
            if track == 0:
                d.text((x, pad + i * lh + asc), text, font=fnt, fill=col + (255,), anchor="ls")
                x += fnt.getlength(text)
            else:
                for c in text:
                    d.text((x, pad + i * lh + asc), c, font=fnt, fill=col + (255,), anchor="ls")
                    x += fnt.getlength(c) + track
    if shadow:
        a = im.getchannel("A").filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.GaussianBlur(shadow))
        a = a.point(lambda v: int(min(255, v * 1.8) * shadow_a))
        sh = Image.new("RGBA", im.size, (6, 2, 8, 0))
        sh.putalpha(a)
        sh.alpha_composite(im)
        im = sh
    return im


def place_scaled(frame, layer, cx, cy, scale, alpha):
    """Draw layer centred at (cx,cy) with sub-pixel smooth scaling."""
    if alpha <= 0:
        return
    w, h = int(layer.width * scale) + 4, int(layer.height * scale) + 4
    x0, y0 = math.floor(cx - w / 2), math.floor(cy - h / 2)
    k = 1 / scale
    data = (k, 0, layer.width / 2 - (cx - x0) * k, 0, k, layer.height / 2 - (cy - y0) * k)
    im = layer.convert("RGBa").transform((w, h), Image.AFFINE, data, Image.BICUBIC).convert("RGBA")
    paste_rgba(frame, im, (x0, y0), alpha)


@lru_cache(maxsize=None)
def sub_layer(text):
    fnt = font("NotoSans-Regular", 38)
    im = Image.new("RGBA", (int(fnt.getlength(text)) + 60, 100), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.text((im.width / 2, 62), text, font=fnt, fill=PAPER + (255,), anchor="ms",
           stroke_width=3, stroke_fill=(20, 16, 26, 255))
    return im


@lru_cache(maxsize=None)
def card_words(text, size):
    """Lay out a kinetic card. Returns [(layer, dx, dy)] relative to the card centre, one per word."""
    fnt = font("NotoSerif-Bold", size)
    lines = text.split("\n")
    lh, sp = int(size * 1.28), fnt.getlength(" ") * 1.15
    out = []
    red = False
    for li, line in enumerate(lines):
        words = []
        for w in line.split(" "):
            segs = []
            for k, part in enumerate(w.split("*")):
                if k:
                    red = not red
                if part:
                    segs.append((part, RED if red else PAPER))
            words.append(segs)
        ws = [sum(fnt.getlength(t) for t, _ in s) for s in words]
        x = -(sum(ws) + sp * (len(ws) - 1)) / 2
        y = (li - (len(lines) - 1) / 2) * lh
        for s, ww in zip(words, ws):
            out.append((text_layer([s], fnt, shadow=12, shadow_a=0.9), x + ww / 2, y))
            x += ww + sp
    return tuple(out)


def draw_lines(frame, f, bar):
    for i, ln in enumerate(LINES):
        a = int(round(ln[0] * FPS))
        b = int(round(ln[1] * FPS))
        if i + 1 < len(LINES):
            b = min(b, int(round(LINES[i + 1][0] * FPS)))
        if not a <= f < b:
            continue
        k = f - a
        fade_in, fade_out = clamp((k + 1) / 6), clamp((b - f) / 4)
        if ln[2] == "sub":
            lay = sub_layer(ln[3])
            base = 900 - (bar - BAR)           # keep clear of the premonition bars
            paste_rgba(frame, lay, ((W - lay.width) / 2, base - 62), min(fade_in, fade_out))
        else:
            (cx, cy), size = ln[4], ln[5]
            words = card_words(ln[3], size)
            drift = 1.0 + 0.035 * k / max(1, b - a)
            for wi, (lay, dx, dy) in enumerate(words):
                t = (k - wi * 3) / 4.0
                if t <= 0:
                    continue
                s = (1.0 + 0.16 * (1 - clamp(t)) ** 2) * drift
                jx = 0.0
                if "*" in ln[3] and RED in _colors(lay) and 0 <= k - wi * 3 < 5:
                    jx = (6, -5, 3, -2, 1)[k - wi * 3]      # impact shake on the red word
                place_scaled(frame, lay, cx + dx * drift + jx, cy + dy * drift, s, min(clamp(t), fade_out))


def _colors(lay):
    a = np.asarray(lay)
    red = (a[..., 0] > 235) & (a[..., 1] < 80) & (a[..., 3] > 200)
    return (RED,) if red.sum() > 200 else ()


# ------------------------------------------------------------------------------------------------ edit segments
def seg_impact(k, f):
    """3 inverted frames of the last T10 frame, 1 flat blood red, 2 black."""
    if k < 3:
        src = load_shot("T10")[-1].astype(np.float32)
        lum = src @ np.array([0.2126, 0.7152, 0.0722], np.float32)
        inv = np.clip((255 - lum - 128) * 1.9 + 128, 0, 255)
        if k == 1:
            inv = 255 - inv                       # one positive flash between the two negatives
        a = 0.72 * inv[..., None] + 0.28 * (255 - src)
        im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
        z = (1.0, 1.06, 1.13)[k]                  # punch-in
        cw, ch = W / z, AH / z
        im = im.resize((W, AH), Image.BICUBIC, box=((W - cw) / 2, (AH - ch) / 2, (W + cw) / 2, (AH + ch) / 2))
        return boxed(np.asarray(im))
    if k == 3:
        a = blank()
        a[:] = BLOOD
        return boxed(a)
    return black_frame()


def jagged(rng, p0, p1, n, amp):
    p0, p1 = np.array(p0, float), np.array(p1, float)
    d = p1 - p0
    nr = np.array([-d[1], d[0]]) / (np.linalg.norm(d) + 1e-9)
    return [p0 + d * (i / n) + nr * (rng.uniform(-amp, amp) if 0 < i < n else 0) for i in range(n + 1)]


@lru_cache(maxsize=1)
def splash_parts():
    """Flat ink splash across the T17 moon: (mask, highlight) per width step, plus the wipe coordinate."""
    masks = []
    moon = np.array([1014.0, 320.0])
    d = np.array([0.95, 0.31])
    nr = np.array([-d[1], d[0]])
    y, x = np.mgrid[0:AH, 0:W].astype(np.float32)
    along_px = (x - moon[0]) * d[0] + (y - moon[1]) * d[1]
    across = (x - moon[0]) * nr[0] + (y - moon[1]) * nr[1]
    wob = fbm(np.random.default_rng(3), AH, W, ((150, .5), (55, .33), (19, .17))) - 0.5
    fine = fbm(np.random.default_rng(4), AH, W, ((34, .6), (11, .4))) - 0.5
    u = np.clip(along_px / 2150 + 0.5, 0, 1)
    spine = across - 55 * np.sin(u * 5.2)
    body = 35 + 170 * np.sin(np.pi * np.clip(u * 0.92 + 0.04, 0, 1)) ** 1.4
    for wm in (0.55, 0.85, 1.05, 1.35, 1.9):
        rng = np.random.default_rng(33)
        sel = (np.abs(spine + wob * 170 * wm) + fine * 55) < body * wm
        m = Image.fromarray((sel * 255).astype(np.uint8))
        hi = Image.new("L", (W, AH), 0)
        dm, dh = ImageDraw.Draw(m), ImageDraw.Draw(hi)
        for _ in range(34):                        # tapered splatter spikes thrown off the stroke
            uu = rng.uniform(0.05, 0.95)
            side = rng.choice([-1, 1])
            half = (35 + 170 * math.sin(math.pi * (uu * 0.92 + 0.04)) ** 1.4) * wm
            root = moon + d * ((uu - 0.5) * 2150) + nr * (55 * math.sin(uu * 5.2) + side * half * 0.55)
            axis = nr * side + d * rng.uniform(0.1, 0.9)
            axis /= np.linalg.norm(axis)
            perp = np.array([-axis[1], axis[0]])
            ln_, wd = rng.uniform(60, 260) * wm, rng.uniform(7, 24) * wm
            tip = root + axis * (half * 0.45 + ln_)
            dm.polygon([tuple(root + perp * wd), tuple(tip), tuple(root - perp * wd)], fill=255)
            r = rng.uniform(5, 17)                 # droplet just past the tip
            c = tip + axis * rng.uniform(14, 70)
            dm.ellipse([c[0] - r, c[1] - r, c[0] + r, c[1] + r], fill=255)
        for off, wdt, u0, u1 in ((-55, 16, 0.12, 0.55), (-20, 7, 0.45, 0.82), (60, 9, 0.6, 0.9)):
            pts = []
            for i in range(30):
                uu = u0 + (u1 - u0) * i / 29
                c = moon + d * ((uu - 0.5) * 2150) + nr * (55 * math.sin(uu * 5.2) + off * wm)
                pts.append((c, wdt * wm * math.sin(math.pi * i / 29)))
            dh.polygon([tuple(c - nr * w) for c, w in pts] + [tuple(c + nr * w) for c, w in pts[::-1]], fill=255)
        masks.append((np.asarray(m), np.asarray(hi)))
    along = (along_px / 2150 + 0.5).astype(np.float32)
    along += 0.015 * np.sin(y / 17.0) + 0.012 * np.sin(x / 11.0 + y / 29.0)
    return masks, along


def t17_tail(k, f):
    """T17 local frames 29..35 (34.2 s on): impact frames, then the red ink splash wiping across the moon."""
    frames = load_shot("T17")
    if k < 31:
        src = frames[k].astype(np.float32)
        lum = src @ np.array([0.2126, 0.7152, 0.0722], np.float32)
        hard = np.where(lum > 105, 255.0, 0.0).astype(np.float32)
        if k == 29:
            hard = 255 - hard
        return boxed(np.repeat(hard[..., None], 3, axis=2).astype(np.uint8))
    a = finish(frames[min(k, 31)], f).copy()
    masks, along = splash_parts()
    j = min(k - 31, 4)
    m, hi = masks[j]
    prog = (0.42, 0.66, 0.86, 1.02, 1.3)[j]
    vis = along < prog
    a[(m > 127) & vis] = BLOOD
    a[(hi > 127) & (m > 127) & vis] = BLOOD_HI
    return boxed(a)


def seg_card(k, f):
    lay = card_line("SOMETHING CAME BACK WITH HIM.", 58, 0.17)
    out = black_frame()
    s = 1.04 - 0.04 * k / 47
    alpha = min(ease((k + 1) / 10), ease((48 - k) / 9))
    place_scaled(out, lay, W / 2, H / 2, s, alpha)
    a = out[BAR:BAR + AH].astype(np.float32)
    add_grain(a, f, 0.010)
    out[BAR:BAR + AH] = np.clip(a, 0, 255).astype(np.uint8)
    return out


@lru_cache(maxsize=None)
def card_line(text, size, tracking):
    return text_layer([[(text, PAPER)]], font("NotoSerif-Regular", size), track=size * tracking, shadow=0)


@lru_cache(maxsize=1)
def crack_data():
    """Spider-web shard polygons around the frame centre, with shared jagged edges."""
    rng = np.random.default_rng(11)
    c = np.array([W * 0.5, AH * 0.47])
    ns = 15
    radii = [0, 70, 165, 300, 480, 720, 1350]
    ang = np.array([2 * math.pi * i / ns + rng.uniform(-0.15, 0.15) for i in range(ns)])
    V = {}
    for i in range(ns):
        for r in range(1, len(radii)):
            rr = radii[r] * (rng.uniform(0.8, 1.18) if r < len(radii) - 1 else 1.0)
            aa = ang[i] + rng.uniform(-0.07, 0.07)
            V[(i, r)] = c + rr * np.array([math.cos(aa), math.sin(aa)])
        V[(i, 0)] = c
    E = {}

    def edge(a, b):
        key = (a, b) if a <= b else (b, a)
        if key not in E:
            p0, p1 = V[key[0]], V[key[1]]
            n = 3
            E[key] = jagged(rng, p0, p1, n, min(16, np.linalg.norm(p1 - p0) * 0.08))
        pts = E[key]
        return pts if key == (a, b) else pts[::-1]

    shards = []
    for i in range(ns):
        j = (i + 1) % ns
        for r in range(len(radii) - 1):
            a0, a1 = (i, r), (i, r + 1)
            b0, b1 = (j, r), (j, r + 1)
            if r == 0:
                poly = edge((i, 0), (i, 1)) + edge((i, 1), (j, 1))[1:] + edge((j, 1), (j, 0))[1:]
            else:
                poly = edge(a0, a1) + edge(a1, b1)[1:] + edge(b1, b0)[1:] + edge(b0, a0)[1:]
            shards.append(dict(poly=[(float(p[0]), float(p[1])) for p in poly], ring=r,
                               off=rng.uniform(-1, 1, 2), rot=rng.uniform(-1, 1), delay=rng.uniform(0, 1.4),
                               vx=rng.uniform(-18, 18), tone=rng.uniform(-1, 1)))
    lines = []
    for (a, b), pts in E.items():
        radial = a[0] == b[0]
        if not radial and rng.random() < 0.18 and a[1] > 2:
            continue                                  # broken ring cracks look less regular
        dist = min(np.linalg.norm(pts[0] - c), np.linalg.norm(pts[-1] - c))
        lines.append((pts, float(dist), radial))
    return c, shards, lines


def draw_cracks(base, c, lines, reach, strength):
    layer = Image.new("L", (W, AH), 0)
    dark = Image.new("L", (W, AH), 0)
    d, dd = ImageDraw.Draw(layer), ImageDraw.Draw(dark)
    for pts, dist, radial in lines:
        if dist > reach:
            continue
        p = [(float(q[0]), float(q[1])) for q in pts]
        w = 3 if radial and dist < 320 else 2 if radial else 1
        d.line(p, fill=255 if radial else 200, width=w)
        dd.line([(x + 3, y + 3) for x, y in p], fill=200, width=w + 1)
    d.ellipse([c[0] - 16, c[1] - 16, c[0] + 16, c[1] + 16], fill=235)
    a = base.astype(np.float32)
    a *= 1 - 0.6 * strength * (np.asarray(dark, np.float32) / 255)[..., None]
    lm = (np.asarray(layer, np.float32) / 255 * strength)[..., None]
    a += (np.array([232, 240, 248], np.float32) - a) * lm
    return np.clip(a, 0, 255).astype(np.uint8)


def seg_crack(k, f):
    """12 frames: cracks spread from the centre over T26's last frame (normal colour), then shards fall away."""
    base = load_shot("T26")[-1]
    c, shards, lines = crack_data()
    fall_from = 5
    reach = (210, 520, 1000, 2000, 2000)[min(k, 4)]
    # refraction: each shard shows the picture slightly displaced once the crack has passed
    disp = min(1.0, (k + 1) / 4)
    src = Image.fromarray(base)
    canvas = Image.new("RGB", (W, AH), (0, 0, 0))
    if k < fall_from:
        canvas.paste(src)
    order = sorted(shards, key=lambda s: -s["ring"])
    for s in order:
        xs, ys = [p[0] for p in s["poly"]], [p[1] for p in s["poly"]]
        x0, y0, x1, y1 = int(max(0, min(xs))), int(max(0, min(ys))), int(min(W, max(xs) + 2)), int(min(AH, max(ys) + 2))
        if x1 - x0 < 2 or y1 - y0 < 2:
            continue
        ring = s["ring"]
        if reach < (0, 70, 165, 300, 480, 720)[ring]:
            continue
        mask = Image.new("L", (x1 - x0, y1 - y0), 0)
        ImageDraw.Draw(mask).polygon([(x - x0, y - y0) for x, y in s["poly"]], fill=255)
        ox, oy = s["off"] * (3 + 9 / (1 + ring)) * disp
        tile = src.crop((x0, y0, x1, y1)).transform((x1 - x0, y1 - y0), Image.AFFINE, (1, 0, ox, 0, 1, oy),
                                                    Image.BILINEAR)
        gain = 1.0 + 0.14 * s["tone"] * disp
        t = k - fall_from - s["delay"] - ring * 0.22 + 1.0      # inner shards go first
        if t > 0:
            gain *= 1.0 + 0.35 * s["rot"] * min(1, t / 2) - 0.07 * t
        tile = tile.point(lambda v, g=gain: int(min(255, max(0, v * g))))
        if t <= 0:
            canvas.paste(tile, (x0, y0), mask)
            continue
        dy = 9 * t + 13.5 * t * t
        dx = s["vx"] * t + (sum(xs) / len(xs) - c[0]) * 0.05 * t
        rot = s["rot"] * 9 * t
        sc = max(0.35, 1 - 0.045 * t)
        ImageDraw.Draw(tile).line([(x - x0, y - y0) for x, y in s["poly"]] + [(xs[0] - x0, ys[0] - y0)],
                                  fill=(215, 226, 240), width=2)
        if sc < 1:
            nw, nh = max(1, int(tile.width * sc)), max(1, int(tile.height * sc))
            tile, mask = tile.resize((nw, nh), Image.BILINEAR), mask.resize((nw, nh), Image.BILINEAR)
        tile = tile.rotate(rot, Image.BILINEAR, expand=True)
        mask = mask.rotate(rot, Image.BILINEAR, expand=True)
        cx, cy = (x0 + x1) / 2 + dx, (y0 + y1) / 2 + dy
        canvas.paste(tile, (int(cx - tile.width / 2), int(cy - tile.height / 2)), mask)
    a = np.asarray(canvas)
    if k < fall_from + 1:
        a = draw_cracks(a, c, lines, reach, 1.0)
    if k >= 10:
        a = (a.astype(np.float32) * (0.7 if k == 10 else 0.35)).astype(np.uint8)
    a = finish(a, f)
    if k == 0:
        a = (a + (255 - a.astype(np.float32)) * 0.35).astype(np.uint8)      # hit flash
    return boxed(a)


# ---- title ---------------------------------------------------------------------------------------------------
def fbm(rng, h, w, scales=((60, 0.55), (22, 0.3), (8, 0.15))):
    out = np.zeros((h, w), np.float32)
    for s, a in scales:
        n = rng.random((h // s + 3, w // s + 3)).astype(np.float32)
        im = Image.fromarray(n, mode="F").resize(((w // s + 3) * s, (h // s + 3) * s), Image.BICUBIC)
        out += a * np.asarray(im, np.float32)[:h, :w]
    return out


@lru_cache(maxsize=1)
def title_data():
    rng = np.random.default_rng(5)
    fnt = font("NotoSerif-Bold", 184)
    text, track = "REMENENCE", 26
    width = tracked_width(text, fnt, track)
    x = (W - width) / 2
    base = 590
    mask = Image.new("L", (W, H), 0)
    d = ImageDraw.Draw(mask)
    boxes = []
    for ch in text:
        d.text((x, base), ch, font=fnt, fill=255, anchor="ls")
        boxes.append((x, x + fnt.getlength(ch)))
        x += fnt.getlength(ch) + track
    bb = mask.getbbox()
    m = np.asarray(mask, np.float32) / 255
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    noise = fbm(rng, H, W)
    order = (1, 6, 3, 8, 0, 4, 7, 2, 5)
    delay = np.zeros((H, W), np.float32)
    for i, (x0, x1) in enumerate(boxes):
        sel = (xx >= x0 - track / 2) & (xx < x1 + track / 2)
        delay[sel] = order[i] * 0.045
    rise = np.clip((bb[3] - yy) / (bb[3] - bb[1]), 0, 1)        # bottom of each letter appears first
    thresh = delay + 0.55 * rise + 0.55 * (noise - 0.5)
    ring = np.asarray(mask.filter(ImageFilter.MaxFilter(7)), np.float32) / 255
    edge = np.clip(ring - m, 0, 1)
    glow = np.asarray(Image.fromarray((ring * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(22)),
                      np.float32) / 255
    haze = np.exp(-(((xx - W / 2) / 720) ** 2 + ((yy - 560) / 250) ** 2)).astype(np.float32)
    ink = np.asarray(Image.fromarray((ring * 255).astype(np.uint8)).filter(ImageFilter.MaxFilter(9))
                     .filter(ImageFilter.GaussianBlur(16)), np.float32) / 255
    # black ink pool under the word
    pool = np.clip((yy - (base + 8) + 95 * (fbm(rng, H, W, ((90, .6), (30, .4))) - 0.5)) / 30, 0, 1)
    pool *= np.exp(-((xx - W / 2) / 760) ** 4)
    pool *= np.clip((base + 190 - yy) / 90, 0, 1)
    drips = []
    ys, xs = np.nonzero(m > 0.5)
    for _ in range(46):
        i = rng.integers(0, len(xs))
        col = xs[i]
        top = ys[xs == col].min()
        drips.append((float(col), float(top) + 4, rng.uniform(30, 150), rng.uniform(2.5, 7), rng.uniform(0.15, 1.2),
                      rng.uniform(0, 6.28)))
    return m, thresh, edge, glow, haze, ink, pool, noise, drips


def seg_title(k, f):
    m, thresh, edge, glow, haze, ink, pool, noise, drips = title_data()
    t = k / FPS
    p = ease(t / 1.45) * 1.55 - 0.1
    a = np.zeros((H, W, 3), np.float32)
    a[:] = (3, 1, 4)
    hz = haze * ease(t / 0.6)
    a += hz[..., None] * np.array([52, 4, 14], np.float32)
    # rising black ink behind the letters
    inkA = np.clip((p + 0.28 - thresh) * 3, 0, 1) * np.clip(ink * 2.2, 0, 1)
    inkA = np.maximum(inkA, pool * ease(t / 0.5))
    a *= 1 - 0.97 * inkA[..., None]
    # upward drips (bleeding up)
    dl = Image.new("L", (W, H), 0)
    d = ImageDraw.Draw(dl)
    for x, y, ln, wd, st, ph in drips:
        g = ease((t - st) / 1.3)
        if g <= 0:
            continue
        n = 14
        pts_l, pts_r = [], []
        for i in range(n + 1):
            u = i / n
            yy = y - u * ln * g
            cx = x + 5 * math.sin(u * 4 + ph + t * 2.0) * u
            hw = wd * (1 - u) ** 0.8 * 0.5
            pts_l.append((cx - hw, yy))
            pts_r.append((cx + hw, yy))
        d.polygon(pts_l + pts_r[::-1], fill=255)
        r = wd * 0.38
        hx, hy = x + 5 * math.sin(4 + ph + t * 2.0), y - ln * g - 6 * g
        d.ellipse([hx - r, hy - r, hx + r, hy + r], fill=int(255 * g))
    dr = np.asarray(dl.filter(ImageFilter.GaussianBlur(0.8)), np.float32) / 255
    a += (np.array(CRIMSON, np.float32) * 0.85 - a) * (dr * np.clip((p - thresh) * 3 + 0.6, 0, 1))[..., None]
    # letters
    rev = np.clip((p - thresh) * 14, 0, 1)
    front = np.clip(1 - (p - thresh) / 0.22, 0, 1) * rev
    breathe = 0.85 + 0.15 * math.sin(t * 5.0)
    a += (glow * rev * 0.75 * breathe)[..., None] * np.array(CRIMSON, np.float32)
    ea = (edge * np.clip((p - thresh) * 14 + 0.3, 0, 1) * (p > thresh - 0.02))[..., None]
    a += (np.array(CRIMSON, np.float32) - a) * ea
    col = np.array(PAPER, np.float32) + (np.array(CRIMSON, np.float32) - np.array(PAPER, np.float32)) * front[..., None]
    a += (col - a) * (m * rev)[..., None]
    a = np.clip(a, 0, 255).astype(np.uint8)
    # slow push
    z = 1.0 + 0.035 * k / 71
    cw, ch = W / z, H / z
    a = np.array(Image.fromarray(a).resize((W, H), Image.BICUBIC,
                                           box=((W - cw) / 2, (H - ch) / 2, (W + cw) / 2, (H + ch) / 2)))
    # COMING SOON
    soon = ease((k - 38) / 10)
    if soon > 0:
        place_scaled(a, card_line("COMING SOON", 40, 0.55), W / 2, 748, 1.0, soon * 0.88)
    # red glitch slice at ~57.0 s (local frames 36..39)
    if 36 <= k < 40:
        j = k - 36
        y0, hh, dx = ((522, 34, 74), (522, 34, -46), (548, 20, 30), (500, 8, -90))[j]
        sl = a[y0:y0 + hh].copy()
        sh = np.roll(sl, dx, axis=1)
        lum = sh.astype(np.float32).max(axis=2, keepdims=True) / 255
        a[y0:y0 + hh] = np.clip(lum * np.array(RED, np.float32) * 1.15 + np.array((14, 0, 2)) * (lum < 0.1), 0, 255)
        a[y0 + hh + 6:y0 + hh + 9] = np.roll(a[y0 + hh + 6:y0 + hh + 9], -dx // 3, axis=1)
        x0, x1 = max(0, 230 + dx), min(W, W - 230 + dx)
        a[y0 - 3:y0 - 1, x0:x1] = RED
    fa = a.astype(np.float32)
    add_grain(fa[BAR:BAR + AH], f, 0.012)
    fa *= min(1.0, (72 - k) / 5)
    out = np.clip(fa, 0, 255).astype(np.uint8)
    out[:BAR] = 0
    out[H - BAR:] = 0
    return out


# ---- sting ---------------------------------------------------------------------------------------------------
def eye_layer(openness, slit, side, dx=0.0):
    """One demon eye as (rgb emission float array, alpha) on a 520x300 patch, 3x supersampled."""
    S = 3
    pw, ph = 520, 300
    im = Image.new("L", (pw * S, ph * S), 0)
    d = ImageDraw.Draw(im)
    cx, cy = pw / 2, ph / 2
    L = 92
    top, bot = [], []
    for i in range(41):
        u = i / 40
        x = cx + side * (u - 0.5) * 2 * L                 # u=0 inner corner, u=1 outer corner
        tilt = 17 - 36 * u                                # inner corner low, outer high: menace
        lid_t = -34 * openness * math.sin(math.pi * u) ** 0.75 * (0.72 + 0.5 * u)
        lid_b = 25 * openness * math.sin(math.pi * u) ** 1.1
        top.append((x * S, (cy + tilt + lid_t) * S))
        bot.append((x * S, (cy + tilt + lid_b + 1.2) * S))
    poly = top + bot[::-1]
    d.polygon(poly, fill=255)
    pup = Image.new("L", im.size, 0)
    dp = ImageDraw.Draw(pup)
    px, py = cx + dx, cy - 2
    hw, hh = 13 * slit, 40
    pts = [((px + side_ * hw * math.sin(math.pi * i / 20) ** 1.3) * S, (py - hh + 2 * hh * i / 20) * S)
           for side_, rng_ in ((1, range(21)), (-1, range(20, -1, -1))) for i in rng_]
    dp.polygon(pts, fill=255)
    pup = ImageChops.multiply(pup, im)
    iris = np.asarray(im.resize((pw, ph), Image.LANCZOS), np.float32) / 255
    pm = np.asarray(pup.resize((pw, ph), Image.LANCZOS), np.float32) / 255
    y, x = np.mgrid[0:ph, 0:pw].astype(np.float32)
    r2 = ((x - px) / 52) ** 2 + ((y - py) / 34) ** 2
    core = np.exp(-r2)[..., None]
    col = np.array((190, 6, 26), np.float32) + core * np.array((90, 90, 60), np.float32)
    rgb = col * (iris * (1 - pm))[..., None]
    g8 = Image.fromarray((iris * 255).astype(np.uint8))
    g1 = np.asarray(g8.filter(ImageFilter.GaussianBlur(12)), np.float32)[..., None] / 255
    g2 = np.asarray(g8.filter(ImageFilter.GaussianBlur(46)), np.float32)[..., None] / 255
    glow = g1 * np.array(RED, np.float32) * 0.75 + g2 * np.array(RED, np.float32) * 1.3
    rgb = rgb + glow * (1 - 0.85 * pm[..., None])
    return rgb


def seg_sting(k, f):
    g = START["@sting"][0] + k
    t_open = int(round(58.9 * FPS))
    t_end = int(round(59.8 * FPS))
    out = black_frame()
    if g < t_open or g >= t_end:
        return out
    j = g - t_open
    openness = (0.12, 0.55, 1.12, 0.96, 1.0)[min(j, 4)]
    slit = 1.25 if j < 9 else max(0.45, 1.25 - 0.3 * (j - 8))       # pupils narrow just before the cut
    grow = 1.0 + 0.004 * j + (0.05 if j >= t_end - t_open - 3 else 0)
    jit = ((0, 0), (1, -1), (-1, 0), (0, 1))[g % 4] if j > 10 else (0, 0)
    canvas = np.zeros((H, W, 3), np.float32)
    for side, ex in ((-1, W / 2 - 165), (1, W / 2 + 165)):
        # side = direction from inner to outer corner: left eye goes left, right eye goes right
        e = eye_layer(openness, slit, side)
        x0, y0 = int(ex - 260) + jit[0], int(H / 2 - 150) + jit[1]
        canvas[y0:y0 + 300, x0:x0 + 520] += e
    canvas = np.clip(canvas, 0, 255).astype(np.uint8)
    cw, ch = W / grow, H / grow
    canvas = np.array(Image.fromarray(canvas).resize((W, H), Image.BICUBIC,
                      box=((W - cw) / 2, (H - ch) / 2, (W + cw) / 2, (H + ch) / 2)))
    canvas[:BAR] = 0
    canvas[H - BAR:] = 0
    return canvas


# ------------------------------------------------------------------------------------------------ shot overlays
def premonition(k, f):
    """T27 post: red duotone, RGB split, ghost echo, heavy grain; bars close to 192 px and back."""
    frames = load_shot("T27")
    n = len(frames)
    a = frames[k].astype(np.float32)
    a = 0.70 * a + 0.20 * frames[max(0, k - 3)] + 0.10 * frames[max(0, k - 6)]
    lum = (a @ np.array([0.33, 0.55, 0.12], np.float32)) / 255.0
    cur_max = frames[k].max(axis=2).astype(np.float32) / 255.0
    v = np.clip(np.maximum(lum * 1.35, cur_max * 0.78), 0, 1) ** 1.05
    lo, hi = np.array((10, 0, 0), np.float32), np.array((255, 42, 61), np.float32)
    duo = lo + (hi - lo) * v[..., None]
    white = np.clip((lum - 0.62) / 0.3, 0, 1)[..., None]        # true flashes stay white
    duo += (255 - duo) * white
    shift = (4, 6, 5)[k % 3]
    b = duo.copy()
    # split on luminance so the fringes show on the duotone edges
    r_src = np.roll(duo[..., 0], shift, axis=1)
    b_src = np.roll(duo[..., 2], -shift, axis=1)
    g_src = duo[..., 1]
    b[..., 0] = r_src
    b[..., 1] = np.maximum(g_src, np.roll(g_src, -shift, axis=1) * 0.55)
    b[..., 2] = b_src
    if k in (0, 1, 2):
        b += (255 - b) * (0.55, 0.25, 0.08)[k]
    b *= vignette()
    add_grain(b, f, 0.05)
    ramp = ease(min(1.0, (k + 1) / 6, (n - k) / 6))
    bar = int(round(BAR + (192 - BAR) * ramp))
    return boxed(np.clip(b, 0, 255).astype(np.uint8), bar), bar


def overlay_t03(frame, f):
    a, b = int(round(6.8 * FPS)), int(round(8.8 * FPS))
    if not a <= f < b:
        return
    alpha = min(ease((f - a + 1) / 10), ease((b - f) / 8))
    s = 1.0 + 0.03 * (f - a) / (b - a)
    lay = t03_card()
    place_scaled(frame, lay, 540, 838, s, alpha)


@lru_cache(maxsize=1)
def t03_card():
    return text_layer([[("ONE WEEK A YEAR.", PAPER)]], font("NotoSerif-Regular", 56), track=56 * 0.17,
                      shadow=14, shadow_a=0.9)


# ------------------------------------------------------------------------------------------------ timeline
def frame_at(f):
    for sid, n in CUT:
        s = START[sid][0]
        if s <= f < s + n:
            break
    k = f - s
    bar = BAR
    if sid.startswith("@black"):
        out = black_frame()
    elif sid == "@impact":
        out = seg_impact(k, f)
    elif sid == "@card":
        out = seg_card(k, f)
    elif sid == "@crack":
        out = seg_crack(k, f)
    elif sid == "@title":
        out = seg_title(k, f)
    elif sid == "@sting":
        out = seg_sting(k, f)
    elif sid == "T17" and k >= 29:
        out = t17_tail(k, f)
    elif sid == "T27":
        out, bar = premonition(k, f)
    else:
        out = boxed(finish(load_shot(sid)[k], f))
        if sid == "T03":
            overlay_t03(out, f)
    out = np.ascontiguousarray(out)
    draw_lines(out, f, bar)
    return out


# ------------------------------------------------------------------------------------------------ output
def contact_frames():
    pick = {}
    special = {"@impact": 0, "@crack": 4, "@title": 58, "@sting": 24, "T03": 40, "T14": 36, "T15": 28,
               "T17": 33, "T27": 22}
    for sid, n in CUT:
        pick[START[sid][0] + special.get(sid, n // 2)] = sid
    return pick


def write_contact(thumbs):
    cols, tw, th, lab = 5, 384, 216, 26
    rows = (len(thumbs) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * tw, rows * (th + lab)), (40, 40, 44))
    d = ImageDraw.Draw(sheet)
    fnt = font("NotoSans-Regular", 17)
    for i, (f, sid, im) in enumerate(thumbs):
        x, y = (i % cols) * tw, (i // cols) * (th + lab)
        sheet.paste(im, (x, y + lab))
        note = "  (PLACEHOLDER)" if sid in MISSING else ""
        d.text((x + 6, y + 3), f"{sid.lstrip('@')}  f{f}  {f / FPS:.2f}s{note}", font=fnt,
               fill=(255, 120, 120) if note else (235, 235, 235))
    sheet.save(os.path.join(OUT, "contact.png"))


def mux(picture, final):
    cmd = ["ffmpeg", "-v", "error", "-y", "-i", picture]
    if os.path.exists(AUDIO):
        cmd += ["-i", AUDIO, "-map", "0:v", "-map", "1:a", "-c:v", "copy",
                "-af", "apad", "-c:a", "aac", "-b:a", "320k", "-ar", "48000", "-t", f"{TOTAL / FPS}"]
        print("audio: muxed", AUDIO)
    else:
        cmd += ["-c:v", "copy"]
        print("audio: NOT FOUND (", AUDIO, ") -> picture only; rerun with --mux-only when it exists")
    tmp = final + ".tmp.mp4"
    subprocess.run(cmd + ["-movflags", "+faststart", tmp], check=True)
    os.replace(tmp, final)


def verify(path):
    r = subprocess.run(["ffprobe", "-v", "error", "-count_frames", "-select_streams", "v:0", "-show_entries",
                        "stream=nb_read_frames,width,height,r_frame_rate", "-of", "default=nw=1", path],
                       capture_output=True, text=True, check=True).stdout
    print("ffprobe:", " ".join(r.split()))
    return f"nb_read_frames={TOTAL}" in r


def main():
    global USE_STILLS
    ap = argparse.ArgumentParser()
    ap.add_argument("--frames", help="comma list of global frames / a-b ranges to save as PNG in edit/test/")
    ap.add_argument("--stills", action="store_true", help="test only: stand in renders/mid_*.png for missing shots")
    ap.add_argument("--mux-only", action="store_true")
    ap.add_argument("--preset", default="medium")
    args = ap.parse_args()
    USE_STILLS = args.stills
    apply_cues()
    os.makedirs(OUT, exist_ok=True)

    if args.frames:
        d = os.path.join(HERE, "test")
        os.makedirs(d, exist_ok=True)
        for part in args.frames.split(","):
            a, _, b = part.partition("-")
            for f in range(int(a), int(b or a) + 1):
                Image.fromarray(frame_at(f)).save(os.path.join(d, f"f{f:04d}.png"))
        return
    if args.mux_only:
        mux(PICTURE, FINAL)
        sys.exit(0 if verify(FINAL) else 1)

    enc = subprocess.Popen(
        ["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-r", str(FPS),
         "-i", "-", "-vf", "scale=out_color_matrix=bt709:out_range=tv:flags=accurate_rnd+full_chroma_int,format=yuv420p",
         "-c:v", "libx264", "-preset", args.preset, "-crf", "17", "-threads", "2",
         "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709", "-color_range", "tv",
         PICTURE], stdin=subprocess.PIPE)
    pick, thumbs = contact_frames(), []
    for f in range(TOTAL):
        im = frame_at(f)
        enc.stdin.write(im.tobytes())
        if f in pick:
            thumbs.append((f, pick[f], Image.fromarray(im).resize((384, 216), Image.LANCZOS)))
        if f % 120 == 0:
            print(f"frame {f}/{TOTAL}", flush=True)
    enc.stdin.close()
    if enc.wait() != 0:
        sys.exit("encode failed")
    write_contact(thumbs)
    mux(PICTURE, FINAL)
    ok = verify(FINAL)
    print("PLACEHOLDERS:", " ".join(sorted(MISSING)) if MISSING else "none")
    if SHORT:
        print("SHORT SHOTS (last frame held):", SHORT)
    print("wrote", FINAL, "and", os.path.join(OUT, "contact.png"))
    if not ok:
        sys.exit("FRAME COUNT IS WRONG")


if __name__ == "__main__":
    main()
