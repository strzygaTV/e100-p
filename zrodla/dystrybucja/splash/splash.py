# Ekran powitalny NAPIERDALATOR - Eltron 100: rzezba autora postarzona (pekniecia, ubytki) i wydrukowana grubym rastrem gazetowym,
# styl kserowanego zina z lat 90., kolory granatowo-czarne. Uzycie: python3 splash.py <zdjecie> <wersja> <wyjscie.png>
import sys, math, random
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageOps
src, ver, out = sys.argv[1], sys.argv[2], sys.argv[3]
W, H, S = 720, 440, 2                      # rozmiar koncowy, liczymy w 2x
random.seed(1990); np.random.seed(1990)
im = Image.open(src).convert('L')
# kadr: popiersie
w0, h0 = im.size; box = (int(w0*0.06), int(h0*0.05), int(w0*0.94), int(h0*0.90)); im = im.crop(box)
ph = H*S; pw = int(im.size[0]*ph/im.size[1]); im = im.resize((pw, ph), Image.LANCZOS)
im = ImageOps.autocontrast(im, cutoff=1)
a = np.asarray(im).astype(np.float32)/255.0
# --- zab czasu: wzery, plamy, pekniecia, ubytki
def blobs(shape, scale, seed):
    rs = np.random.RandomState(seed); small = rs.rand(shape[0]//scale+2, shape[1]//scale+2).astype(np.float32)
    return np.asarray(Image.fromarray((small*255).astype(np.uint8)).resize((shape[1], shape[0]), Image.BICUBIC)).astype(np.float32)/255.0
n1 = blobs(a.shape, 90, 1); n2 = blobs(a.shape, 28, 2); n3 = blobs(a.shape, 7, 3)
stain = np.clip((n1*0.6+n2*0.4-0.5)*2.2, 0, 1)
a = a*(1-0.26*stain)                                                    # zacieki, brud
pit = (n3*0.6+n2*0.4) > 0.74; a = np.where(pit, a*0.62, a)               # wzery w kamieniu
chip = (n1*0.45+n2*0.55) > 0.72; a = np.where(chip, a*0.28+0.03, a)      # odpryski / ubytki
img = Image.fromarray((np.clip(a,0,1)*255).astype(np.uint8)); d = ImageDraw.Draw(img)
def crack(x, y, ang, length, width):
    pts = [(x, y)]
    for i in range(length):
        ang += random.uniform(-0.45, 0.45); x += math.cos(ang)*random.uniform(5, 11); y += math.sin(ang)*random.uniform(5, 11); pts.append((x, y))
        if random.random() < 0.07 and width > 1: crack(x, y, ang+random.choice([-1, 1])*random.uniform(0.5, 1.1), length//3, max(1, width-1))
    d.line(pts, fill=8, width=width); d.line([(px+width, py+1) for px, py in pts], fill=150, width=1)
for (fx, fy, ang, ln, wd) in [(0.48, 0.02, 1.45, 46, 4), (0.30, 0.30, 0.6, 30, 3), (0.72, 0.42, 2.3, 34, 3), (0.20, 0.62, -0.3, 40, 4), (0.62, 0.70, 1.9, 26, 3), (0.50, 0.50, 1.2, 18, 2)]:
    crack(pw*fx, ph*fy, ang, ln, wd*S//2+1)
a = np.asarray(img.filter(ImageFilter.GaussianBlur(0.8))).astype(np.float32)/255.0
a = np.clip((a-0.45)*1.45+0.56, 0, 1)                                     # mocny kontrast jak na ksero
# --- gruby raster gazetowy (punkty na siatce obroconej o 45 stopni)
cell = 7.4
yy, xx = np.mgrid[0:a.shape[0], 0:a.shape[1]].astype(np.float32)
c, s = math.cos(math.radians(45)), math.sin(math.radians(45))
u = (xx*c+yy*s)/cell; v = (-xx*s+yy*c)/cell
du = u-np.floor(u)-0.5; dv = v-np.floor(v)-0.5; dist = np.sqrt(du*du+dv*dv)
dark = 1.0-np.asarray(Image.fromarray((a*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(2.0))).astype(np.float32)/255.0
rad = np.sqrt(np.clip(dark, 0, 1))*0.72
dots = np.clip((rad-dist)*cell*0.9+0.5, 0, 1)                           # 1 = farba
# --- plansza
ink = np.array([6, 10, 28], np.float32); paper = np.array([196, 214, 240], np.float32); navy = np.array([14, 30, 84], np.float32)
canvas = np.zeros((H*S, W*S, 3), np.float32); canvas[:] = ink
# tlo: granatowa poswiata + szum kserokopii
gy, gx = np.mgrid[0:H*S, 0:W*S].astype(np.float32); glow = np.exp(-(((gx-W*S*0.30)/(W*S*0.45))**2+((gy-H*S*0.5)/(H*S*0.7))**2))
canvas += (navy-ink)[None, None, :]*glow[:, :, None]*0.9
x0 = int(W*S*0.03); x1 = min(W*S, x0+pw); sub = dots[:, :x1-x0]
tile = paper[None, None, :]*(1-sub[:, :, None])+ink[None, None, :]*sub[:, :, None]
# rzezba jako wydarty kawalek gazety: nierowna krawedz
edge = blobs((H*S, x1-x0), 12, 9); xs = np.arange(x1-x0)[None, :].astype(np.float32); mask = (xs < (x1-x0)-18-edge*46) & (xs > 6+edge[:, ::-1]*20)
ys = np.arange(H*S)[:, None].astype(np.float32); mask &= (ys > 10+blobs((H*S, x1-x0), 14, 4)*22) & (ys < H*S-10-blobs((H*S, x1-x0), 14, 5)*22)
canvas[:, x0:x1] = np.where(mask[:, :, None], tile, canvas[:, x0:x1])
noise = np.random.rand(H*S, W*S).astype(np.float32); canvas *= (0.90+0.2*noise)[:, :, None]
speck = np.random.rand(H*S, W*S) > 0.9985; canvas[speck] = paper*0.8
res = Image.fromarray(np.clip(canvas, 0, 255).astype(np.uint8)); d = ImageDraw.Draw(res)
def F(name, size):
    for p in ['/usr/share/fonts/truetype/bebas-neue/BebasNeue-Bold.ttf', '/usr/share/fonts/truetype/bebas-neue/BebasNeue-Regular.ttf']:
        if name == 'bebas':
            try: return ImageFont.truetype(p, size)
            except Exception: pass
    for p in ['/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf', '/usr/share/fonts/truetype/freefont/FreeMonoBold.ttf']:
        try: return ImageFont.truetype(p, size)
        except Exception: pass
    return ImageFont.load_default()
import glob
bb = [p for p in glob.glob('/usr/share/fonts/**/*ebas*', recursive=True)]
def FB(size):
    for p in sorted(bb, key=lambda q: ('Bold' not in q, q)):
        try: return ImageFont.truetype(p, size)
        except Exception: pass
    return F('mono', size)
tx = x1+int(10*S); P = tuple(int(v) for v in paper); B = (70, 140, 255)
d.text((tx, 40*S), "NAPIERDALATOR", font=FB(62*S), fill=P)
tw = d.textlength("NAPIERDALATOR", font=FB(62*S)); d.text((tx+tw+3*S, 44*S), "TM", font=F('mono', 11*S), fill=P)
d.rectangle([tx, 112*S, W*S-24*S, 116*S], fill=B)
d.text((tx, 122*S), "ELTRON 100", font=FB(50*S), fill=B)
d.text((tx, 180*S), "WZMACNIACZ  •  PEDALBOARD  •  AUTOMAT PERKUSYJNY", font=F('mono', 9*S), fill=P)
d.text((tx, 196*S), "DEATH METAL AMP  •  DRUM MACHINE", font=F('mono', 10*S), fill=(130, 160, 215))
# naklejka "autor" jak z maszyny do pisania
d.text((tx, 250*S), "AUTOR / AUTHOR:", font=F('mono', 11*S), fill=(130, 160, 215))
d.text((tx, 266*S), "RON CYANIDE", font=FB(58*S), fill=P)
d.text((tx, 330*S), "FEKALIA DIABŁA", font=FB(30*S), fill=B)
if ver: d.text((tx, 376*S), "wersja " + ver, font=F('mono', 12*S), fill=P)   # pusta wersja = numer dopisuje program
d.text((tx, 396*S), "underground od lat 90.  •  GNU GPL 3", font=F('mono', 10*S), fill=(130, 160, 215))
# podpis pod rzezba, jak w gazecie
d.rectangle([x0+14*S, H*S-44*S, x0+150*S, H*S-22*S], fill=tuple(int(v) for v in ink)); d.text((x0+20*S, H*S-41*S), "RON CYANIDE", font=F('mono', 13*S), fill=P)
# linie skanowania (monitor CRT)
arr = np.asarray(res).astype(np.float32); arr[::4*S//2] *= 0.82; res = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8))
res = res.resize((W, H), Image.LANCZOS); res.save(out)
