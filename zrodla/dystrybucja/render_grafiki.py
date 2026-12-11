# Fotorealistyczne tlo wzmacniacza NAPIERDALATOR (Eltron 100) - render proceduralny (numpy + PIL), skala 2x.
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
import sys, os

S = 2
W, H = 800 * S, 836 * S
OUT = sys.argv[1] if len(sys.argv) > 1 else '/home/claude/gfx/out'
os.makedirs(OUT, exist_ok=True)
rng = np.random.default_rng(1666)
FONTS = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'fonts')
BEBAS = '/usr/share/fonts/opentype/bebas-neue/BebasNeue-Bold.otf'
SANSB = '/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf'
SANS = '/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf'
L = np.array([-0.45, -0.65, 0.62]); L = L / np.linalg.norm(L)       # swiatlo z gory-lewej (y w dol obrazu)
V = np.array([0.0, 0.0, 1.0]); Hh = (L + V) / np.linalg.norm(L + V)

def noise(h, w, scale, seed=None, octaves=4):
    r = np.random.default_rng(seed) if seed is not None else rng
    out = np.zeros((h, w), np.float32); amp = 1.0; tot = 0
    for o in range(octaves):
        sh, sw = max(2, int(h / scale) + 2), max(2, int(w / scale) + 2)
        a = r.random((sh, sw)).astype(np.float32)
        im = Image.fromarray((a * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC)
        out += amp * (np.asarray(im, np.float32) / 255.0); tot += amp; amp *= 0.5; scale /= 2.0
    return out / tot

def blur(a, r):
    if r <= 0: return a
    im = Image.fromarray(np.clip(a * 255 / max(1e-6, a.max()) if a.max() > 1 else a * 255, 0, 255).astype(np.uint8))
    return np.asarray(im.filter(ImageFilter.GaussianBlur(r)), np.float32) / 255.0 * (a.max() if a.max() > 1 else 1)

def _box(a, k, axis):
    if k < 1: return a
    pad = [(0, 0), (0, 0)]; pad[axis] = (k + 1, k)
    p = np.pad(a, pad, mode='edge').astype(np.float64); c = np.cumsum(p, axis=axis)
    n = a.shape[axis]
    if axis == 0: return ((c[2 * k + 1:2 * k + 1 + n] - c[0:n]) / (2 * k + 1)).astype(np.float32)
    return ((c[:, 2 * k + 1:2 * k + 1 + n] - c[:, 0:n]) / (2 * k + 1)).astype(np.float32)
def fblur(a, r):  # rozmycie ~gaussowskie (3x box) na liczbach zmiennoprzecinkowych
    a = a.astype(np.float32)
    if r < 0.5:
        return a
    k = max(1, int(round(r * 0.9)))
    for _ in range(3):
        a = _box(_box(a, k, 0), k, 1)
    return a

def rrect_mask(h, w, x0, y0, x1, y1, rad, soft=1.0):
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    cx = np.clip(xx, x0 + rad, x1 - rad); cy = np.clip(yy, y0 + rad, y1 - rad)
    d = np.sqrt((xx - cx) ** 2 + (yy - cy) ** 2) - rad      # <0 wewnatrz
    return d

def smooth(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1); return t * t * (3 - 2 * t)

def normals(hm, strength):
    gy, gx = np.gradient(hm * strength)
    n = np.dstack([-gx, -gy, np.ones_like(hm)]); n /= np.linalg.norm(n, axis=2, keepdims=True); return n

def shade(n, base, spec=0.3, rough=20.0, amb=0.35, env=None):
    ndl = np.clip((n * L).sum(2), 0, 1); ndh = np.clip((n * Hh).sum(2), 0, 1)
    col = base * (amb + (1 - amb) * ndl)[..., None] + (spec * ndh ** rough)[..., None]
    if env is not None:
        # odbicie "studia": jasne softboxy u gory, ciemna podloga
        ry = -n[..., 1]; refl = env[0] * smooth(0.15, 0.75, ry) + env[1] * np.exp(-((n[..., 0] + 0.35) ** 2) / 0.02) * smooth(0.0, 0.6, ry)
        col = col + refl[..., None]
    return col

img = np.zeros((H, W, 3), np.float32)

# ---------- tlo: ciemna sciana studia (panele akustyczne) + podloga z desek ----------
yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
wall = np.array([0.055, 0.052, 0.055]) * (0.75 + 0.5 * noise(H, W, 300, 3)[..., None])
# panele akustyczne: delikatne pionowe fugi
fug = (np.abs(((xx / S) % 133) - 66) > 65).astype(np.float32)
wall *= (1 - 0.35 * fblur(fug, 2))[..., None]
vign = 1 - 0.55 * (((xx - W * 0.45) / W) ** 2 + ((yy - H * 0.35) / H) ** 2)
img[:] = wall * vign[..., None]
# swiatlo punktowe na scianie za glowa
glow = np.exp(-(((xx - W * 0.5) / (W * 0.45)) ** 2 + ((yy - 300 * S) / (260 * S)) ** 2))
img += glow[..., None] * np.array([0.10, 0.06, 0.04])
# podloga od y=748 (deski)
FY = 752 * S
floor = yy >= FY
plank = noise(H, W, 40, 5, 3); grain = noise(H, W, 6, 6, 2)
wood = np.dstack([0.16 + 0.10 * plank, 0.09 + 0.06 * plank, 0.05 + 0.03 * plank]) * (0.8 + 0.4 * grain[..., None])
seams = (np.abs(((xx / S + 37 * np.floor((yy - FY) / (S * 22))) % 160) - 80) > 79.2) | (np.abs(((yy - FY) / S) % 22 - 11) > 10.6)
wood *= (1 - 0.5 * seams.astype(np.float32))[..., None]
fdepth = np.clip((yy - FY) / (H - FY), 0, 1)
wood *= (0.55 + 0.45 * fdepth)[..., None]
img = np.where(floor[..., None], wood, img)
# listwa przypodlogowa
img[FY - 4 * S:FY] = img[FY - 4 * S:FY] * 0.3 + 0.02

# ---------- gorny pasek (szczotkowane aluminium anodowane na czarno) ----------
TB = 86 * S
br = fblur(rng.random((TB, W)).astype(np.float32), 0.6)
brs = np.asarray(Image.fromarray((br * 255).astype(np.uint8)).resize((W, TB)).filter(ImageFilter.BoxBlur(0)), np.float32) / 255
streak = np.repeat(rng.random((TB, 1)).astype(np.float32), W, 1)
streak = fblur(streak * 0.6 + 0.4 * np.asarray(Image.fromarray((rng.random((TB, W // 40)) * 255).astype(np.uint8)).resize((W, TB), Image.BICUBIC), np.float32) / 255, 0.8)
top = np.array([0.075, 0.075, 0.08]) * (0.8 + 0.4 * streak[..., None])
ty = np.arange(TB, dtype=np.float32)[:, None]
top *= (1.15 - 0.35 * ty / TB)[..., None]
img[:TB] = top
img[TB - 2 * S:TB] = 0.01; img[TB - 3 * S:TB - 2 * S] = 0.16

def composite(dst, col, alpha):
    a = np.clip(alpha, 0, 1)[..., None]; return dst * (1 - a) + col * a

def drop_shadow(dst, mask, dx, dy, r, strength):
    sh = np.roll(np.roll(mask, int(dy), 0), int(dx), 1)
    sh = fblur(sh.astype(np.float32), r)
    return dst * (1 - strength * sh)[..., None]

def tolex(h, w, seed):
    g = noise(h, w, 3.0 * S, seed, 3); g2 = noise(h, w, 14 * S, seed + 1, 2)
    return 0.6 * g + 0.4 * g2

def box(x, y, w, h, rad):
    return rrect_mask(H, W, x * S, y * S, (x + w) * S, (y + h) * S, rad * S)

# wkrety w rogach plyty
def screw(img, cx, cy, r=4.5):
    d = np.sqrt((xx - cx * S) ** 2 + (yy - cy * S) ** 2) - r * S; m = (d < 0).astype(np.float32)
    hm = np.sqrt(np.clip(1 - ((xx - cx * S) ** 2 + (yy - cy * S) ** 2) / (r * S) ** 2, 0, 1))
    slot = (np.abs((xx - cx * S) * 0.7 + (yy - cy * S) * 0.7) < 0.9 * S) & (d < -1.2 * S)
    hm = hm - 0.6 * slot
    c = shade(normals(hm, 3.0 * S), np.array([0.62, 0.62, 0.64]), 0.9, 30, 0.3, env=(0.2, 0.4))
    img = drop_shadow(img, m, 1 * S, 1.5 * S, 1.2 * S, 0.5)
    return composite(img, c, fblur(m, 0.6))
def text_mask(txt, font, size, x, y, anchor='lm', spacing=0):
    m = Image.new('L', (W, H), 0); d = ImageDraw.Draw(m)
    f = ImageFont.truetype(font, int(size * S))
    if spacing:
        cx = x * S
        widths = [d.textlength(ch, font=f) for ch in txt]; total = sum(widths) + spacing * S * (len(txt) - 1)
        if anchor[0] == 'm': cx -= total / 2
        for ch, wd in zip(txt, widths): d.text((cx, y * S), ch, fill=255, font=f, anchor='l' + anchor[1]); cx += wd + spacing * S
    else:
        d.text((x * S, y * S), txt, fill=255, font=f, anchor=anchor)
    return np.asarray(m, np.float32) / 255.0
# ====================== WZMACNIACZ I KOLUMNA wzorowane na prawdziwym Eltronie 100 (czarny panel) ======================
ALLURA = FONTS + '/Allura-Regular.ttf'; RIGHT = FONTS + '/Righteous-Regular.ttf'
SANSBI = '/usr/share/fonts/truetype/liberation/LiberationSans-BoldItalic.ttf'
WHITE = np.array([0.90, 0.89, 0.85])
bru = np.asarray(Image.fromarray((rng.random((H, W // 60)) * 255).astype(np.uint8)).resize((W, H), Image.BICUBIC), np.float32) / 255
def poly_mask(pts):
    m = Image.new('L', (W, H), 0); ImageDraw.Draw(m).polygon([(x * S, y * S) for x, y in pts], fill=255)
    return np.asarray(m, np.float32) / 255.0
def line_mask(x0, y0, x1, y1, wd=1.0):
    m = Image.new('L', (W, H), 0); ImageDraw.Draw(m).line([(x0 * S, y0 * S), (x1 * S, y1 * S)], fill=255, width=max(1, int(round(wd * S))))
    return np.asarray(m, np.float32) / 255.0
def bar(img, x, y, w, h, rad, base=0.05, spec=0.35, sh=True, depth=4.0):
    d = box(x, y, w, h, rad); m = (d < 0).astype(np.float32)
    if sh: img = drop_shadow(img, m, 1 * S, 3 * S, 3 * S, 0.6)
    tx = tolexA
    c = shade(normals(smooth(0, min(w, h) * 0.45 * S, -d) + 0.03 * tx, depth), np.array([base, base, base * 1.04]) * (0.85 + 0.3 * tx[..., None]), spec, 16, 0.4)
    return composite(img, c, fblur(m, 0.6))
def dscrew(img, cx, cy, r=3.2, base=0.16):
    d = np.sqrt((xx - cx * S) ** 2 + (yy - cy * S) ** 2) - r * S; m = (d < 0).astype(np.float32)
    hm = np.sqrt(np.clip(1 - ((xx - cx * S) ** 2 + (yy - cy * S) ** 2) / (r * S) ** 2, 0, 1))
    slot = ((np.abs((xx - cx * S) * 0.7 + (yy - cy * S) * 0.7) < 0.7 * S) | (np.abs((xx - cx * S) * 0.7 - (yy - cy * S) * 0.7) < 0.7 * S)) & (d < -1.0 * S)
    hm = hm - 0.6 * slot
    c = shade(normals(hm, 2.5 * S), np.array([base, base, base * 1.03]), 0.6, 30, 0.3)
    return composite(img, c, fblur(m, 0.6))
tolexA = tolex(H, W, 11)

# ---------- GLOWA (20,104,760,228): niska czarna skrzynka, listwy, naroza z wkretami, czarny panel z bialym sitodrukiem ----------
HX, HY, HW, HH = 20, 104, 760, 228
dH = box(HX, HY, HW, HH, 5); mH = (dH < 0).astype(np.float32)
img = drop_shadow(img, mH, 6 * S, 14 * S, 14 * S, 0.75)
img = composite(img, np.array([0.03, 0.03, 0.032]), mH)
PX, PY, PW, PH = HX + 14, HY + 16, HW - 28, HH - 30
dPl = box(PX, PY, PW, PH, 1.5); mPl = (dPl < 0).astype(np.float32)
fine = noise(H, W, 1.6 * S, 12, 2)
pan = np.array([0.030, 0.030, 0.033]) * (0.78 + 0.44 * fine[..., None])
cPl = shade(normals(0.035 * fine, 3.0), pan, 0.10, 8, 0.75)
cPl += (0.022 * np.exp(-((yy - (PY + 30) * S) / (80 * S)) ** 2))[..., None]
img = composite(img, cPl, mPl)
img *= (1 - 0.55 * mPl * np.exp(-np.clip(yy - PY * S, 0, None) / (7 * S)))[..., None]          # cien od gornej listwy
img *= (1 - 0.35 * mPl * np.exp(-np.clip(xx - PX * S, 0, None) / (5 * S)))[..., None]
# listwy: gora, dol, boki
img = bar(img, HX, HY, 14, HH, 4, 0.045); img = bar(img, HX + HW - 14, HY, 14, HH, 4, 0.045)
img = bar(img, HX, HY, HW, 16, 5, 0.055, 0.45); img = bar(img, HX, HY + HH - 14, HW, 14, 5, 0.05, 0.4)
# naroza (zaokraglone klocki z wkretem), lekko wystajace
for (cx, cy) in [(HX - 4, HY - 3), (HX + HW - 34, HY - 3), (HX - 4, HY + HH - 19), (HX + HW - 34, HY + HH - 19)]:
    img = bar(img, cx, cy, 38, 22, 9, 0.06, 0.5)
    img = dscrew(img, cx + 19, cy + 11, 3.4, 0.20)
# bialy sitodruk
silk = np.zeros((H, W), np.float32)
silk = np.maximum(silk, line_mask(PX + 6, HY + 72, PX + PW - 6, HY + 72, 0.9))
for i in range(1, 8):
    silk = np.maximum(silk, line_mask(HX + 18 + i * 90, HY + 72, HX + 18 + i * 90, HY + HH - 15, 0.9))
nm = text_mask('NAPIERDALATOR', BEBAS, 43, PX + 14, HY + 46, 'lm', spacing=1.5)
print('napier w', (np.where(nm.max(0) > 0.5)[0].max()) / S)
silk = np.maximum(silk, nm)
EX = 318
el = text_mask('eltron 100', RIGHT, 31, EX, HY + 37, 'lm'); print('eltron w', (np.where(el.max(0) > 0.5)[0].max()) / S)
silk = np.maximum(silk, el)
silk = np.maximum(silk, 0.85 * text_mask('WZMACNIACZ GITAROWY  •  BY RON CYANIDE / FEKALIA DIABŁA', SANSB, 6.6, EX + 2, HY + 61, 'lm'))
# znak UNITROS ELTRUS (wlasny, uproszczony emblemat: kwadrat z litera U i paskami)
def znak(mask, x, y, s, small=True):
    m = Image.new('L', (W, H), 0); d = ImageDraw.Draw(m)
    q = lambda v: int(round(v * S))
    d.rounded_rectangle([q(x), q(y), q(x + s), q(y + s)], radius=q(s * 0.14), outline=255, width=max(1, q(s * 0.09)))
    # litera U z poziomymi paskami po lewej
    d.line([(q(x + s * 0.62), q(y + s * 0.22)), (q(x + s * 0.62), q(y + s * 0.62))], fill=255, width=max(1, q(s * 0.13)))
    d.arc([q(x + s * 0.28), q(y + s * 0.36), q(x + s * 0.68), q(y + s * 0.80)], 0, 180, fill=255, width=max(1, q(s * 0.13)))
    for k in range(3):
        yy0 = y + s * (0.22 + 0.14 * k); d.line([(q(x + s * 0.20), q(yy0)), (q(x + s * 0.40), q(yy0))], fill=255, width=max(1, q(s * 0.07)))
    a = np.asarray(m, np.float32) / 255.0
    a = np.maximum(a, text_mask('UNITROS', SANSB, s * 0.62, x + s * 1.25, y + s * 0.34, 'lm'))
    a = np.maximum(a, text_mask('ELTRUS', SANS, s * 0.40, x + s * 1.9, y + s * 0.86, 'lm'))
    return np.maximum(mask, a)
silk = znak(silk, 500, HY + 24, 19)
# opisy miernika i wylacznikow
VX, VY, VW, VH = 592, HY + 21, 84, 37
silk = np.maximum(silk, 0.9 * text_mask('KONTROLA MOCY', SANSB, 5.6, VX + VW / 2, VY + VH + 7, 'mm'))
silk = np.maximum(silk, 0.9 * text_mask('SIEĆ', SANSB, 5.6, 707, HY + 65, 'mm'))
silk = np.maximum(silk, 0.9 * text_mask('GOTOWOŚĆ', SANSB, 5.6, 741, HY + 65, 'mm'))
img = composite(img, WHITE, fblur(silk, 0.35) * 0.93)
# miernik wychylowy (kremowa tarcza za szybka); wskazowke rysuje program
dV = box(VX, VY, VW, VH, 2.5); mV = (dV < 0).astype(np.float32)
dVb = box(VX - 3, VY - 3, VW + 6, VH + 6, 4); mVb = (dVb < 0).astype(np.float32)
img = composite(img, shade(normals(-smooth(0, 3 * S, -dVb), 3.0), np.array([0.02, 0.02, 0.022]), 0.5, 25, 0.5), mVb)
face = np.array([0.86, 0.80, 0.60]) * (1.05 - 0.30 * (yy - VY * S) / (VH * S))[..., None]
face = face * (0.92 + 0.16 * noise(H, W, 30 * S, 77, 2))[..., None]
img = composite(img, face, mV)
sc = Image.new('RGBA', (W, H), (0, 0, 0, 0)); dsc = ImageDraw.Draw(sc)
pvx, pvy, rad = (VX + VW / 2) * S, (VY + VH + 14) * S, 40 * S
import math
for k in range(0, 11):
    a = math.radians(-42 + 84 * k / 10); big = k % 5 == 0
    x0, y0 = pvx + math.sin(a) * rad, pvy - math.cos(a) * rad; x1, y1 = pvx + math.sin(a) * (rad + (5 if big else 3) * S), pvy - math.cos(a) * (rad + (5 if big else 3) * S)
    dsc.line([(x0, y0), (x1, y1)], fill=(170, 30, 20, 255) if k >= 8 else (20, 18, 14, 255), width=int((1.3 if big else 0.9) * S))
dsc.arc([pvx - rad, pvy - rad, pvx + rad, pvy + rad], 270 - 42, 270 + 20, fill=(20, 18, 14, 255), width=max(1, int(0.8 * S)))
dsc.arc([pvx - rad, pvy - rad, pvx + rad, pvy + rad], 270 + 20, 270 + 42, fill=(170, 30, 20, 255), width=int(1.8 * S))
sca = np.asarray(sc, np.float32) / 255.0
img = composite(img, sca[..., :3], sca[..., 3] * mV)
img *= (1 - 0.45 * mV * np.exp(-np.clip(yy - VY * S, 0, None) / (4 * S)))[..., None]
img += (0.05 * mV * smooth(0, 1, 1 - (xx - VX * S) / (VW * S) - (yy - VY * S) / (VH * S)))[..., None]
# czerwone wylaczniki klawiszowe
for i, lit in enumerate([True, False]):
    sx, sy, sw, sh_ = 696 + i * 34, HY + 24, 22, 32
    dq = box(sx - 2, sy - 2, sw + 4, sh_ + 4, 3); mq = (dq < 0).astype(np.float32)
    img = composite(img, np.array([0.008, 0.008, 0.008]), mq)
    dk = box(sx, sy, sw, sh_, 2); mk = (dk < 0).astype(np.float32)
    t = np.clip((yy - sy * S) / (sh_ * S), 0, 1)
    hmk = smooth(0, 2.5 * S, -dk) * 0.6 + (np.abs(t - 0.5) * (1.0 if lit else -1.0)) * 0.8        # klawisz wklesly/przechylony
    red = np.array([0.80, 0.07, 0.05]) if lit else np.array([0.42, 0.04, 0.035])
    ck = shade(normals(hmk, 2.2 * S), red, 0.5, 25, 0.45)
    if lit: ck += (0.25 * np.exp(-(((xx - (sx + sw / 2) * S) / (9 * S)) ** 2 + ((yy - (sy + sh_ * 0.5) * S) / (12 * S)) ** 2)))[..., None] * np.array([1.0, 0.25, 0.1])
    img = composite(img, ck, fblur(mk, 0.5))
    if lit:
        gl = np.exp(-(((xx - (sx + sw / 2) * S) / (26 * S)) ** 2 + ((yy - (sy + sh_ / 2) * S) / (30 * S)) ** 2)) * 0.22 * (1 - mk)
        img += gl[..., None] * np.array([1.0, 0.15, 0.05])

# ---------- KOLUMNA Eltron 100 (20,352,300,400): widok z lekkim skosem, srebrna tabliczka, tkanina z iskierkami ----------
CX, CY, CW, CH = 20, 352, 300, 400
FX = CX + 36; FW = CX + CW - 4 - FX
dF = box(FX, CY, FW, CH, 3); mF = (dF < 0).astype(np.float32)
mSd = poly_mask([(CX + 6, CY + 12), (FX + 2, CY), (FX + 2, CY + CH), (CX + 6, CY + CH - 9)])
mAll = np.clip(mF + mSd, 0, 1)
img = drop_shadow(img, mAll, 10 * S, 6 * S, 16 * S, 0.7)
cs = np.exp(-(((yy - (CY + CH + 2) * S) / (5 * S)) ** 2)) * smooth(-10 * S, 30 * S, -(np.abs(xx - (CX + CW / 2) * S) - CW / 2 * S))
img *= (1 - 0.8 * cs)[..., None]
tx2 = tolex(H, W, 31)
# bok (w cieniu) z wpuszczanym uchwytem
sg = np.clip((xx - (CX + 6) * S) / (30 * S), 0, 1)
cSd = np.array([0.030, 0.030, 0.032])[None, None, :] * (0.55 + 0.5 * sg + 0.35 * tx2)[..., None]
img = composite(img, cSd, fblur(mSd, 0.6))
dHn = box(CX + 13, CY + 168, 17, 54, 3); mHn = (dHn < 0).astype(np.float32)
img = composite(img, np.array([0.006, 0.006, 0.007]), mHn)
rim = np.exp(-(dHn / (1.2 * S)) ** 2); img = composite(img, np.array([0.13, 0.13, 0.14]), rim * 0.8 * mSd)
img = composite(img, np.array([0.07, 0.07, 0.075]), (box(CX + 17, CY + 186, 9, 18, 2) < 0).astype(np.float32))
# front: skrzynia lakierowana na czarno
hmF = smooth(0, 6 * S, -dF) + 0.10 * tx2
img = composite(img, shade(normals(hmF, 5.0), np.array([0.055, 0.055, 0.058]) * (0.8 + 0.4 * tx2[..., None]), 0.3, 12, 0.35), fblur(mF, 0.7))
# wpuszczona przegroda
dBf = box(FX + 9, CY + 9, FW - 18, CH - 18 - 8, 1.5); mBf = (dBf < 0).astype(np.float32)
img = composite(img, np.array([0.022, 0.022, 0.024]), mBf)
img *= (1 - 0.5 * mBf * np.exp(-np.clip(-dBf, 0, None) / (4 * S)))[..., None]
# srebrna tabliczka
TXb, TYb, TWb, THb = FX + 12, CY + 13, FW - 24, 40
dT = box(TXb, TYb, TWb, THb, 1); mT = (dT < 0).astype(np.float32)
rowsT = np.repeat(rng.random((H, 1)).astype(np.float32), W, 1)
alu = np.array([0.70, 0.70, 0.72]) * (0.90 + 0.14 * fblur(0.6 * rowsT + 0.4 * bru, 0.5))[..., None]
alu = alu * (1.10 - 0.25 * (yy - TYb * S) / (THb * S))[..., None]
alu += (0.10 * np.exp(-((xx - (TXb + TWb * 0.3) * S + (yy - TYb * S) * 0.8) / (30 * S)) ** 2))[..., None]
img = drop_shadow(img, mT, 0, 1 * S, 1.5 * S, 0.5)
img = composite(img, alu, fblur(mT, 0.5))
bt = znak(np.zeros((H, W), np.float32), TXb + 8, TYb + 8, 22)
img = composite(img, np.array([0.03, 0.03, 0.035]), bt * 0.95)
RED = np.array([0.46, 0.13, 0.10])
sm = text_mask('Eltron', ALLURA, 39, TXb + 92, TYb + THb / 2 + 1, 'lm')
sm = np.maximum(sm, fblur(sm, 0.5 * S) * 1.6)                                   # pogrubienie kreski
sm = np.maximum(sm, text_mask('100', SANSBI, 22, TXb + TWb - 9, TYb + THb / 2 + 2, 'rm'))
print('script w', np.where(sm.max(0) > 0.5)[0].min() / S, np.where(sm.max(0) > 0.5)[0].max() / S)
img = composite(img, RED, np.clip(sm, 0, 1) * 0.95)
# tkanina maskownicy: grafitowa, z jasnymi iskierkami
GX, GY, GW, GH = FX + 12, CY + 56, FW - 24, CH - 56 - 22
print('grille', GX, GY, GW, GH)
dG = box(GX, GY, GW, GH, 1.5); mG = (dG < 0).astype(np.float32)
per = 2.0 * S
wx = 0.5 + 0.5 * np.sin(xx / per * np.pi * 2); wy = 0.5 + 0.5 * np.sin(yy / (per * 1.3) * np.pi * 2)
thread = 0.55 * wx + 0.45 * wy
spk = rng.random((H // 3 + 1, W // 2 + 1)).astype(np.float32)
spk = np.asarray(Image.fromarray((spk * 255).astype(np.uint8)).resize((W, H), Image.NEAREST), np.float32) / 255
fleck = smooth(0.80, 0.97, spk)
cl = noise(H, W, 60 * S, 43, 3)
clothc = np.array([0.030, 0.030, 0.033])[None, None, :] * (0.7 + 0.6 * cl)[..., None] + ((0.06 + 0.60 * fleck) * thread)[..., None] * np.array([0.80, 0.80, 0.84])
inner = smooth(0, 9 * S, -dG)
clothc *= (0.40 + 0.60 * inner)[..., None]
clothc *= (0.85 + 0.35 * (1 - (yy - GY * S) / (GH * S)) * (1 - 0.4 * (xx - GX * S) / (GW * S)))[..., None]
img = composite(img, clothc, mG)
rimG = np.exp(-((dG - 0.8 * S) / (0.9 * S)) ** 2); img = composite(img, np.array([0.11, 0.11, 0.115]), rimG * 0.7 * mBf)
for sx in (FX + 4.5, FX + FW - 4.5):
    for k in range(5):
        img = dscrew(img, sx, CY + 40 + k * 80, 1.9, 0.22)
# cokol
img = bar(img, FX - 1, CY + CH - 11, FW + 2, 11, 2, 0.04, 0.3, sh=False)

# ---------- PANEL KOLUMNY I MIKROFONOW (rack 336,352,444,400) ----------
RX, RY, RW, RH = 336, 352, 444, 400
dR = box(RX, RY, RW, RH, 8); mR = (dR < 0).astype(np.float32)
img = drop_shadow(img, mR, 8 * S, 10 * S, 14 * S, 0.75)
rows2 = np.repeat(rng.random((H, 1)).astype(np.float32), W, 1)
br2 = fblur(0.6 * rows2 + 0.4 * bru, 0.5)
dark = np.array([0.105, 0.105, 0.115]) * (0.85 + 0.3 * br2[..., None])
hmR = smooth(0, 5 * S, -dR)
cR = shade(normals(hmR, 3.0), dark, 0.25, 12, 0.6)
band2 = np.exp(-((yy - (RY + 60) * S) / (90 * S)) ** 2) * (0.7 + 0.6 * rows2)
cR += (0.05 * band2)[..., None]
img = composite(img, cR, fblur(mR, 0.6))
for (cx, cy) in [(RX + 10, RY + 10), (RX + RW - 10, RY + 10), (RX + 10, RY + RH - 10), (RX + RW - 10, RY + RH - 10)]:
    img = screw(img, cx, cy, 5)
# wglebiony ekran (szklo) na wykres
SX, SY, SW, SH = RX + 14, RY + 250, RW - 28, RH - 264
dS = box(SX, SY, SW, SH, 6); mS = (dS < 0).astype(np.float32)
bezS = box(SX - 4, SY - 4, SW + 8, SH + 8, 8); mbz = (bezS < 0).astype(np.float32)
img = composite(img, shade(normals(-smooth(0, 4 * S, -bezS), 3.0), np.array([0.05, 0.05, 0.055]), 0.4, 20, 0.5), mbz)
scr = np.array([0.015, 0.018, 0.02]) + np.array([0.02, 0.01, 0.005]) * (1 - (yy - SY * S) / (SH * S))[..., None]
img = composite(img, scr, mS)
# odblask na szybie
refl = smooth(0, 1, 1 - (xx - SX * S) / (SW * S) - (yy - SY * S) / (SH * S) * 0.6) * (((xx - SX * S) + (yy - SY * S) * 1.3) < SW * S * 0.55)
img += (0.035 * refl * mS)[..., None]
# wewnetrzny cien ekranu
inS = smooth(0, 6 * S, -dS); img *= (0.55 + 0.45 * inS * mS + (1 - mS))[..., None] ** 1

# ---------- TABLICZKA Z DEDYKACJA (mosiadz) 20,762,760,66 ----------
BX, BY, BW, BH = 20, 762, 760, 66
dBp = box(BX, BY, BW, BH, 6); mBp = (dBp < 0).astype(np.float32)
img = drop_shadow(img, mBp, 3 * S, 5 * S, 6 * S, 0.8)
br3 = fblur(0.6 * np.repeat(rng.random((H, 1)).astype(np.float32), W, 1) + 0.4 * bru, 0.5)
brass = np.array([0.62, 0.48, 0.24]) * (0.82 + 0.25 * br3[..., None])
cBp = shade(normals(smooth(0, 3 * S, -dBp), 3.0), brass, 0.4, 12, 0.55)
cBp += np.exp(-((yy - (BY + 18) * S) / (14 * S)) ** 2)[..., None] * np.array([0.18, 0.14, 0.07])
img = composite(img, cBp, fblur(mBp, 0.6))
for (cx, cy) in [(BX + 9, BY + BH / 2), (BX + BW - 9, BY + BH / 2)]:
    img = screw(img, cx, cy, 4.5)

out = np.clip(img, 0, 1) ** (1 / 1.0)
Image.fromarray((out * 255).astype(np.uint8)).save(OUT + '/eltron_bg.jpg', quality=90, optimize=True)
Image.fromarray((out * 255).astype(np.uint8)).resize((800, 836), Image.LANCZOS).save(OUT + '/eltron_bg_preview.png')

# ---------- GALKA: biala czapka na czarnym kolnierzu (jak w Eltronie); wskaznik rysuje program ----------
K = 200
ky, kx = np.mgrid[0:K, 0:K].astype(np.float32); c = K / 2 - 0.5
r = np.sqrt((kx - c) ** 2 + (ky - c) ** 2); ang = np.arctan2(ky - c, kx - c)
R1, R2 = K * 0.46, K * 0.335
alpha = np.clip(R1 + 0.8 - r, 0, 1)
knurl = 0.5 + 0.5 * np.cos(ang * 48)
hm = np.where(r < R2, 1.25 + 0.22 * np.sqrt(np.clip(1 - (r / R2) ** 2, 0, 1)), 0.55 + 0.45 * smooth(R1, R2 + 1, r) + 0.02 * knurl * (r > R2 + 4))
hm = fblur(hm, 1.0)
gy, gx = np.gradient(hm * 34)
n = np.dstack([-gx, -gy, np.ones_like(hm)]); n /= np.linalg.norm(n, axis=2, keepdims=True)
ndl = np.clip((n * L).sum(2), 0, 1); ndh = np.clip((n * Hh).sum(2), 0, 1)
ring = (r >= R2)
capc = np.array([0.90, 0.89, 0.84]); skc = np.array([0.045, 0.045, 0.05])
base = np.where(ring[..., None], skc * (0.8 + 0.4 * knurl[..., None]), capc)
amb = np.where(ring, 0.35, 0.62)
col = base * (amb + (1 - amb) * ndl)[..., None] + (np.where(ring, 0.30, 0.20) * ndh ** np.where(ring, 22, 40))[..., None]
# cien na obwodzie czapki + delikatny odblask
col *= (1 - 0.35 * np.exp(-((r - R2) / 3.0) ** 2) * (r < R2 + 6))[..., None]
capr = np.exp(-(((kx - c + R2 * 0.35) / (R2 * 0.5)) ** 2 + ((ky - c + R2 * 0.45) / (R2 * 0.3)) ** 2)) * (r < R2)
col += (0.07 * capr)[..., None]
col *= np.where(r < R2, 0.86 + 0.14 * np.clip(1 - ((kx - c) * 0.5 + (ky - c) * 0.75) / R2, 0, 1.4) / 1.4, 1.0)[..., None]
sh = np.zeros((K, K), np.float32); sh[r < R1 + 1] = 1
shi = np.roll(np.roll(sh, 7, 0), 4, 1); shi = fblur(shi, 6) * 0.75
outk = np.zeros((K, K, 4), np.float32)
outk[..., 3] = np.clip(shi + alpha * (1 - shi), 0, 1)
outk[..., :3] = (np.clip(col, 0, 1) * alpha[..., None]) / np.maximum(outk[..., 3:4], 1e-4)
Image.fromarray((np.clip(outk, 0, 1) * 255).astype(np.uint8), 'RGBA').save(OUT + '/eltron_knob.png', optimize=True)
print('ok', os.path.getsize(OUT + '/eltron_bg.jpg'), os.path.getsize(OUT + '/eltron_knob.png'))

