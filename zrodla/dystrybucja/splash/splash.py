# Ekran powitalny NAPIERDALATOR - Eltronus: rzezba autora postarzona (pekniecia, ubytki) i wydrukowana grubym rastrem gazetowym,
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
    t = Image.fromarray(np.clip(col, 0, 255).astype(np.uint8)); dd = ImageDraw.Draw(t)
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
    # kartka wyjeta z ognia: brzegi wypalone dookola (nierowne jezory), zweglony rant, przypalony papier, dziury po iskrach
    de = np.minimum(np.minimum(xx2, ww-xx2), np.minimum(yy2, hh-yy2))
    bite = 3*S+blobs((hh, ww), 70, 61)*26*S+blobs((hh, ww), 22, 62)*13*S+blobs((hh, ww), 6, 63)*5*S
    depth = de-bite                                                                    # >0 = papier ocalal
    holes = (blobs((hh, ww), 14, 64)*0.6+blobs((hh, ww), 5, 65)*0.4) > (0.84+0.12*np.clip(de/(90.0*S), 0, 1))
    hole_d = np.asarray(Image.fromarray((holes*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(3*S))).astype(np.float32)/255.0
    depth = np.minimum(depth, (0.32-hole_d)*60*S)
    m = m & (depth > 0)
    alpha = np.asarray(Image.fromarray((m*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.8))).astype(np.float32)
    col = col*0.80+navy[None, None, :]*0.20*(col.mean(axis=2, keepdims=True)/255.0+0.35)   # lekko wtopiona w granat
    scorch = np.clip(1.0-depth/(30.0*S), 0, 1)**1.8                                     # przypalenie: ciemnieje ku brzegowi
    col = col*(1-0.78*scorch[:, :, None])+np.array([30, 30, 44], np.float32)[None, None, :]*0.5*scorch[:, :, None]
    char = np.clip(1.0-depth/(6.0*S), 0, 1)**1.3                                             # zweglony rant
    col = col*(1-char[:, :, None])+np.array([5, 5, 9], np.float32)[None, None, :]*char[:, :, None]
    ashrim = np.clip(1.0-np.abs(depth-2.0*S)/(1.6*S), 0, 1)*(blobs((hh, ww), 3, 66) > 0.55)  # siwy popiol na samej krawedzi
    col = col*(1-0.7*ashrim[:, :, None])+np.array([150, 160, 182], np.float32)[None, None, :]*0.7*ashrim[:, :, None]
    return Image.fromarray(np.dstack([np.clip(col, 0, 255), alpha]).astype(np.uint8), 'RGBA').rotate(-3.5, resample=Image.BICUBIC, expand=True)
def lay(bg, sheet, x, y):
    al = sheet.split()[3]; sh = Image.new('RGBA', bg.size, (0, 0, 0, 0)); blk = Image.new('RGBA', sheet.size, (0, 0, 4, 255)); blk.putalpha(al.point(lambda v: int(v*0.45)))
    sh.paste(blk, (x+7*S, y+9*S), blk); sh = sh.filter(ImageFilter.GaussianBlur(5*S)); bg = Image.alpha_composite(bg.convert('RGBA'), sh); bg.paste(sheet, (x, y), sheet); return bg.convert('RGB')
sheet = make_sheet(); sc = (H*S*0.98)/sheet.size[1]; sheet = sheet.resize((int(sheet.size[0]*sc), int(sheet.size[1]*sc)), Image.LANCZOS)
canvas = np.zeros((H*S, W*S, 3), np.float32); canvas[:] = ink
gy, gx = np.mgrid[0:H*S, 0:W*S].astype(np.float32); glow = np.exp(-(((gx-W*S*0.30)/(W*S*0.45))**2+((gy-H*S*0.5)/(H*S*0.7))**2))
canvas += (navy-ink)[None, None, :]*glow[:, :, None]*0.9
x0 = int(4*S); x1 = x0+sheet.size[0]-int(6*S)
# tlo z prawej: koncert z lat 80. (rysowany, same sylwetki bez twarzy): swiatla, dym, kapela z gitarami, perkusja, piece, publika
def concert():
    ws, hs = W*S, H*S; rr = random.Random(1987)
    Lg = Image.new('L', (ws, hs), 0); dl = ImageDraw.Draw(Lg)
    for cx, sp, br in [(0.50, 0.10, 120), (0.62, -0.06, 170), (0.74, 0.03, 200), (0.86, -0.09, 150), (0.96, 0.05, 110), (0.68, 0.16, 90)]:
        x_top = cx*ws; x_bot = (cx+sp)*ws; wb = rr.uniform(34, 60)*S
        dl.polygon([(x_top-3*S, 0), (x_top+3*S, 0), (x_bot+wb, hs*0.80), (x_bot-wb, hs*0.80)], fill=br)
    Lg = np.asarray(Lg.filter(ImageFilter.GaussianBlur(9*S))).astype(np.float32)/255.0
    smoke = np.clip(blobs((hs, ws), 60, 81)*0.7+blobs((hs, ws), 18, 82)*0.3, 0, 1)
    band = np.exp(-((gy-hs*0.60)/(hs*0.22))**2)                                         # jasna mgla za kapela
    light = np.clip(Lg*(0.55+0.6*smoke)+band*smoke*0.75, 0, 1)
    M = Image.new('L', (ws, hs), 0); d2 = ImageDraw.Draw(M); fl_y = hs*0.76
    def amp(x, w, h):                                                                  # sciana piecow
        d2.rectangle([x, fl_y-h, x+w, fl_y], fill=205)
    for x in (0.455, 0.525, 0.875, 0.945): amp(x*ws, 0.066*ws, hs*0.27)
    def player(cx, h, lean, gdir):
        u = h/100.0; top = fl_y-h; hx = cx+lean*1.6*u                                      # hx: glowa wysunieta (headbanging)
        sh = top+26*u; hip = top+58*u
        d2.polygon([(cx-13*u, sh), (cx+13*u, sh), (cx+7*u, hip), (cx-7*u, hip)], fill=255)                                             # szerokie barki, waski pas
        d2.polygon([(cx-7*u, hip-2*u), (cx+7*u, hip-2*u), (cx+6*u, hip+6*u), (cx-6*u, hip+6*u)], fill=255)                             # biodra
        for sgn in (-1, 1):                                                                                                         # nogi szeroko, ciezkie buty
            kx = cx+sgn*11*u; ky = hip+21*u; fx = cx+sgn*15*u
            d2.line([(cx+sgn*5*u, hip+2*u), (kx, ky)], fill=255, width=int(8*u)); d2.line([(kx, ky), (fx, fl_y-2*u)], fill=255, width=int(6.5*u))
            d2.polygon([(fx-5*u, fl_y-6*u), (fx+sgn*11*u, fl_y-4*u), (fx+sgn*11*u, fl_y), (fx-5*u, fl_y)], fill=255)
        d2.ellipse([hx-6.5*u, top+6*u, hx+6.5*u, top+22*u], fill=255)                                                                   # glowa
        d2.polygon([(hx-7*u, top+9*u), (hx+7*u, top+9*u), (hx+9*u+lean*0.5*u, top+30*u), (hx+4*u+lean*1.0*u, top+43*u), (hx-1*u+lean*0.6*u, top+34*u), (hx-6*u+lean*1.0*u, top+41*u), (hx-9*u+lean*0.5*u, top+29*u)], fill=255)  # wlosy lecace w dol
        d2.line([(cx, sh+1*u), (hx, top+20*u)], fill=255, width=int(7*u))                                                              # szyja
        # gitara V nisko na pasku, gryf skosnie w gore
        bx = cx-gdir*3*u; by = hip-3*u; nx = cx+gdir*40*u; ny = top+26*u
        d2.line([(bx, by), (nx, ny)], fill=255, width=int(3.4*u))
        d2.polygon([(nx-2*u, ny-2*u), (nx+gdir*9*u, ny-7*u), (nx+gdir*7*u, ny+2*u)], fill=255)                                          # glowka
        d2.polygon([(bx+gdir*8*u, by-9*u), (bx-gdir*24*u, by-10*u), (bx-gdir*9*u, by+2*u), (bx-gdir*18*u, by+19*u), (bx+gdir*10*u, by+3*u)], fill=255)  # korpus V
        d2.line([(cx+gdir*11*u, sh+3*u), (cx+gdir*20*u, sh+16*u)], fill=255, width=int(5*u)); d2.line([(cx+gdir*20*u, sh+16*u), (cx+gdir*26*u, top+37*u)], fill=255, width=int(4.5*u))  # reka na gryfie
        d2.line([(cx-gdir*11*u, sh+3*u), (cx-gdir*15*u, sh+18*u)], fill=255, width=int(5*u)); d2.line([(cx-gdir*15*u, sh+18*u), (bx-gdir*2*u, by-2*u)], fill=255, width=int(4.5*u))    # reka kostkujaca
    # perkusja z tylu, na podescie
    dx = 0.70*ws; dy = fl_y-hs*0.10
    d2.rectangle([dx-0.075*ws, dy, dx+0.075*ws, fl_y], fill=215)
    d2.ellipse([dx-0.034*ws, dy-0.10*hs, dx+0.034*ws, dy+0.015*hs], fill=235)                                                        # jedna duza centrala
    for ox in (-0.058, 0.058): d2.rectangle([dx+ox*ws-0.016*ws, dy-0.075*hs, dx+ox*ws+0.016*ws, dy], fill=235)                        # kotly po bokach
    for ox in (-0.022, 0.022): d2.rectangle([dx+ox*ws-0.014*ws, dy-0.135*hs, dx+ox*ws+0.014*ws, dy-0.10*hs], fill=235)                # tomy
    for ox, oy, rw in ((-0.075, -0.20, 0.028), (0.078, -0.21, 0.03), (-0.045, -0.245, 0.02), (0.05, -0.24, 0.02)):
        d2.ellipse([dx+ox*ws-rw*ws, dy+oy*hs-3*S, dx+ox*ws+rw*ws, dy+oy*hs+3*S], fill=235); d2.line([(dx+ox*ws, dy+oy*hs), (dx+ox*ws, dy)], fill=225, width=2*S)  # talerze na statywach
    d2.ellipse([dx-0.012*ws, dy-0.235*hs, dx+0.012*ws, dy-0.185*hs], fill=235)                                                        # perkusista: glowa, barki, rece z palkami
    d2.polygon([(dx-0.03*ws, dy-0.18*hs), (dx+0.03*ws, dy-0.18*hs), (dx+0.02*ws, dy-0.12*hs), (dx-0.02*ws, dy-0.12*hs)], fill=235)
    d2.line([(dx-0.028*ws, dy-0.175*hs), (dx-0.05*ws, dy-0.22*hs), (dx-0.066*ws, dy-0.27*hs)], fill=235, width=3*S); d2.line([(dx+0.028*ws, dy-0.175*hs), (dx+0.052*ws, dy-0.16*hs), (dx+0.07*ws, dy-0.20*hs)], fill=235, width=3*S)
    player(0.575*ws, hs*0.40, -4, 1); player(0.825*ws, hs*0.41, 4, -1); player(0.95*ws, hs*0.36, -3, -1)
    d2.rectangle([0.44*ws, fl_y, ws, fl_y+5*S], fill=255)                                                                             # krawedz sceny
    # publika: glowy, rece w gorze, rogi
    for k in range(64):
        px = rr.uniform(0.43, 1.02)*ws; py = hs*rr.uniform(0.90, 1.03); r0 = rr.uniform(9, 15)*S
        d2.ellipse([px-r0, py-r0, px+r0, py+r0*1.3], fill=255); d2.polygon([(px-r0*1.25, py-r0*0.4), (px+r0*1.25, py-r0*0.4), (px+r0*1.9, hs), (px-r0*1.9, hs)], fill=255)
        if rr.random() < 0.55:
            ax = px+rr.uniform(-10, 10)*S; ay = py-rr.uniform(34, 70)*S; hx = ax+rr.uniform(-9, 9)*S
            d2.line([(px+rr.choice((-1, 1))*r0, py), (hx, ay)], fill=255, width=int(5*S)); d2.ellipse([hx-5*S, ay-6*S, hx+5*S, ay+5*S], fill=255)
            if rr.random() < 0.6: d2.line([(hx-3*S, ay-3*S), (hx-5*S, ay-15*S)], fill=255, width=int(2.4*S)); d2.line([(hx+3*S, ay-3*S), (hx+5*S, ay-15*S)], fill=255, width=int(2.4*S))
    M = np.asarray(M.filter(ImageFilter.GaussianBlur(1.1*S))).astype(np.float32)/255.0
    # ziarno jak z odbitki: gruby raster
    cell2 = 5.0*S; uu = (gx*0.8+gy*0.6)/cell2; vv = (-gx*0.6+gy*0.8)/cell2; dd2 = np.sqrt((uu-np.floor(uu)-0.5)**2+(vv-np.floor(vv)-0.5)**2)
    val = np.clip(light*(1-M*0.93)+0.05*(1-M), 0, 1); ht = np.clip((np.sqrt(val)*0.74-dd2)*cell2*0.7+0.5, 0, 1)
    img = val*0.55+ht*val*0.6
    # widac tylko z prawej, przechodzi miekko w kartke i w ciemne brzegi
    win = np.clip((gx-(x1-40*S))/(150.0*S), 0, 1)**1.3*np.clip((ws-gx)/(60.0*S)+0.55, 0, 1)*np.clip(gy/(50.0*S)+0.5, 0, 1)
    return img*win
cc = concert(); canvas += np.array([44, 92, 200], np.float32)[None, None, :]*cc[:, :, None]*0.62
canvas = np.asarray(lay(Image.fromarray(np.clip(canvas, 0, 255).astype(np.uint8)), sheet, x0, int(H*S*0.01))).astype(np.float32)
# osobny obrazek samej kartki (okna "O wtyczce", zgloszenie bledu): na jednolitym tle okna
if len(sys.argv) > 4:
    pb = Image.new('RGB', (sheet.size[0]+24*S, sheet.size[1]+24*S), (4, 6, 14)); pb = lay(pb, sheet, 8*S, 6*S); pb.resize((pb.size[0]//S, pb.size[1]//S), Image.LANCZOS).save(sys.argv[4], quality=90)
# rozsypany popiol: platki i pyl, najgesciej przy kartce i u dolu
ys, xs = H*S, W*S; near = np.exp(-np.clip(gx-x1+34*S, 0, None)/(38.0*S))*(0.30+0.70*(gy/ys)**1.5)+0.6*np.exp(-(ys-gy)/(20.0*S))*np.exp(-np.clip(gx-x1, 0, None)/(70.0*S))
dust = (np.random.rand(ys, xs) < 0.020*near); canvas[dust] = canvas[dust]*0.4+np.array([120, 130, 152], np.float32)*0.6
fl = Image.new('L', (xs, ys), 0); fd = ImageDraw.Draw(fl); rr = random.Random(77)
for k in range(900):
    px = rr.uniform(0, xs); py = rr.uniform(0, ys)
    if rr.random() > float(near[int(py), int(px)])*1.15: continue
    r1 = rr.uniform(1.0, 4.2)*S; r2 = r1*rr.uniform(0.35, 0.9); fd.ellipse([px-r1, py-r2, px+r1, py+r2], fill=rr.randint(90, 255))
fl = np.asarray(fl.filter(ImageFilter.GaussianBlur(0.6))).astype(np.float32)/255.0
tint = np.where(blobs((ys, xs), 4, 71) > 0.5, 1.0, 0.12)[:, :, None]                    # czesc platkow siwa, czesc zweglona
canvas = canvas*(1-fl[:, :, None]*0.85)+np.array([138, 148, 170], np.float32)[None, None, :]*tint*fl[:, :, None]*0.85
noise = np.random.rand(H*S, W*S).astype(np.float32); canvas *= (0.90+0.2*noise)[:, :, None]
speck = np.random.rand(H*S, W*S) > 0.9985; canvas[speck] = paper*0.8
res = Image.fromarray(np.clip(canvas, 0, 255).astype(np.uint8)); d = ImageDraw.Draw(res)
tx = x1+int(10*S); P = tuple(int(v) for v in paper); B = (70, 140, 255)
d.text((tx, 40*S), "NAPIERDALATOR", font=FB(62*S), fill=P)
tw = d.textlength("NAPIERDALATOR", font=FB(62*S)); d.text((tx+tw+3*S, 44*S), "TM", font=F('mono', 11*S), fill=P)
d.rectangle([tx, 112*S, W*S-24*S, 116*S], fill=B)
d.text((tx, 122*S), "ELTRONUS", font=FB(50*S), fill=B)
d.text((tx, 180*S), "WZMACNIACZ  •  PEDALBOARD  •  AUTOMAT PERKUSYJNY", font=F('mono', 9*S), fill=P)
d.text((tx, 196*S), "DEATH METAL AMP  •  DRUM MACHINE", font=F('mono', 10*S), fill=(130, 160, 215))
# autor: maly, dyskretny podpis na dole
if ver: d.text((tx, 356*S), "wersja " + ver, font=F('mono', 12*S), fill=P)   # pusta wersja = numer dopisuje program
d.text((tx, 380*S), "underground od lat 90.  •  GNU GPL 3", font=F('mono', 10*S), fill=(130, 160, 215))
d.text((tx, 398*S), "autor: Ron Cyanide / FEKALIA DIABŁA", font=F('mono', 9*S), fill=(96, 122, 170))
# linie skanowania (monitor CRT)
arr = np.asarray(res).astype(np.float32); arr[::4*S//2] *= 0.82; res = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8))
res = res.resize((W, H), Image.LANCZOS); res.save(out)
