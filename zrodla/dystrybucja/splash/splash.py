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
# --- kartka z ksero: zniszczony, podarty papier, lezy krzywo na tle i rzuca cien (bez zadnej ramki)
ink = np.array([6, 10, 28], np.float32); paper = np.array([196, 214, 240], np.float32); navy = np.array([14, 30, 84], np.float32)
def make_sheet():
    hh, ww = dots.shape; ww = min(ww, int(W*S*0.47)); sub = dots[:, :ww].copy()
    # smugi tonera (pionowe pasy jak z zuzytego ksero) i pieprz
    streak = blobs((1, ww), 9, 21)[0]; sub = np.clip(sub+np.clip(streak-0.80, 0, 1)[None, :]*1.6*(np.random.rand(hh, ww) > 0.35), 0, 1)
    sub = np.where(np.random.rand(hh, ww) > 0.9965, 1.0, sub)
    # papier: pozolkle/brudne plamy, zagniecenia (zalamania swiatla), slad zlozenia na cztery
    tone = 1.0-0.16*np.clip((blobs((hh, ww), 60, 31)-0.45)*2.5, 0, 1)-0.07*blobs((hh, ww), 5, 32)
    yy2, xx2 = np.mgrid[0:hh, 0:ww].astype(np.float32)
    for k in range(9):
        ang = random.uniform(0, math.pi); off = random.uniform(0.15, 0.85)*(ww*abs(math.cos(ang))+hh*abs(math.sin(ang)))
        dline = xx2*math.cos(ang)+yy2*math.sin(ang)-off; tone += np.where(dline > 0, 0.05, -0.05)*np.exp(-np.abs(dline)/(5.0*S))*random.uniform(0.6, 1.3)
    for pos, ax in [(hh*0.51, 0), (ww*0.49, 1)]:
        dl = (yy2-pos) if ax == 0 else (xx2-pos); tone += np.where(dl > 0, 0.07, -0.09)*np.exp(-np.abs(dl)/(3.0*S)); sub = np.where((np.abs(dl) < 1.2*S) & (np.random.rand(hh, ww) > 0.55), sub*0.25, sub)
    col = paper[None, None, :]*np.clip(tone, 0.55, 1.08)[:, :, None]; col = col*(1-sub[:, :, None])+ink[None, None, :]*sub[:, :, None]
    # podpis jak z maszyny do pisania, na samym papierze
    t = Image.fromarray(np.clip(col, 0, 255).astype(np.uint8)); dd = ImageDraw.Draw(t)
    dd.rectangle([16*S, hh-52*S, 150*S, hh-30*S], fill=tuple(int(v) for v in paper*0.97)); dd.text((22*S, hh-49*S), "RON CYANIDE", font=F('mono', 13*S), fill=tuple(int(v) for v in ink))
    col = np.asarray(t).astype(np.float32)
    # podarte brzegi: grube szarpniecia + drobne wloski, urwany rog, naddarcie z boku
    def edge(n, sc, seed, amp): return blobs((1, n), sc, seed)[0]*amp
    L = 6*S+edge(hh, 20, 41, 14*S)+edge(hh, 3, 42, 4*S); R = ww-6*S-edge(hh, 16, 43, 18*S)-edge(hh, 3, 44, 4*S)
    T = 6*S+edge(ww, 18, 45, 12*S)+edge(ww, 3, 46, 4*S); Bm = hh-6*S-edge(ww, 22, 47, 16*S)-edge(ww, 3, 48, 4*S)
    m = (xx2 > L[:, None]) & (xx2 < R[:, None]) & (yy2 > T[None, :]) & (yy2 < Bm[None, :])
    m &= ((ww-xx2)+yy2) > 46*S+edge(hh, 4, 49, 10*S)[:, None]                        # urwany prawy gorny rog
    m &= (xx2+(hh-yy2)*1.3) > 30*S+edge(hh, 4, 50, 8*S)[:, None]                       # nadgryziony lewy dolny rog
    tear = np.abs(yy2-hh*0.33-(ww-xx2)*0.35) < (2.2*S*np.clip((xx2-ww*0.72)/(ww*0.28), 0, 1)); m &= ~tear   # naddarcie od prawej krawedzi
    alpha = np.asarray(Image.fromarray((m*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.7))).astype(np.float32)
    # jasne wlokna papieru na samym rozdarciu
    inner = np.asarray(Image.fromarray((m*255).astype(np.uint8)).filter(ImageFilter.MinFilter(2*S+1))).astype(np.float32)/255.0
    rim = (alpha/255.0)*(1-inner); col = col*(1-rim[:, :, None])+np.array([232, 238, 248], np.float32)[None, None, :]*rim[:, :, None]
    return Image.fromarray(np.dstack([np.clip(col, 0, 255), alpha]).astype(np.uint8), 'RGBA').rotate(-3.5, resample=Image.BICUBIC, expand=True)
def lay(bg, sheet, x, y):
    al = sheet.split()[3]; sh = Image.new('RGBA', bg.size, (0, 0, 0, 0)); blk = Image.new('RGBA', sheet.size, (0, 0, 4, 255)); blk.putalpha(al.point(lambda v: int(v*0.75)))
    sh.paste(blk, (x+7*S, y+9*S), blk); sh = sh.filter(ImageFilter.GaussianBlur(5*S)); bg = Image.alpha_composite(bg.convert('RGBA'), sh); bg.paste(sheet, (x, y), sheet); return bg.convert('RGB')
sheet = make_sheet(); sc = (H*S*0.98)/sheet.size[1]; sheet = sheet.resize((int(sheet.size[0]*sc), int(sheet.size[1]*sc)), Image.LANCZOS)
canvas = np.zeros((H*S, W*S, 3), np.float32); canvas[:] = ink
gy, gx = np.mgrid[0:H*S, 0:W*S].astype(np.float32); glow = np.exp(-(((gx-W*S*0.30)/(W*S*0.45))**2+((gy-H*S*0.5)/(H*S*0.7))**2))
canvas += (navy-ink)[None, None, :]*glow[:, :, None]*0.9
x0 = int(4*S); x1 = x0+sheet.size[0]-int(6*S)
canvas = np.asarray(lay(Image.fromarray(np.clip(canvas, 0, 255).astype(np.uint8)), sheet, x0, int(H*S*0.01))).astype(np.float32)
# osobny obrazek samej kartki (okna "O wtyczce", zgloszenie bledu): na jednolitym tle okna
if len(sys.argv) > 4:
    pb = Image.new('RGB', (sheet.size[0]+24*S, sheet.size[1]+24*S), (4, 6, 14)); pb = lay(pb, sheet, 8*S, 6*S); pb.resize((pb.size[0]//S, pb.size[1]//S), Image.LANCZOS).save(sys.argv[4], quality=90)
noise = np.random.rand(H*S, W*S).astype(np.float32); canvas *= (0.90+0.2*noise)[:, :, None]
speck = np.random.rand(H*S, W*S) > 0.9985; canvas[speck] = paper*0.8
res = Image.fromarray(np.clip(canvas, 0, 255).astype(np.uint8)); d = ImageDraw.Draw(res)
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
# linie skanowania (monitor CRT)
arr = np.asarray(res).astype(np.float32); arr[::4*S//2] *= 0.82; res = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8))
res = res.resize((W, H), Image.LANCZOS); res.save(out)
