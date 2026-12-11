from PIL import Image, ImageDraw, ImageFont, ImageFilter
import random, math
S=1024; im=Image.new('RGBA',(S,S),(0,0,0,0)); d=ImageDraw.Draw(im)
# tlo: zaokraglony kwadrat, granat -> czern
bg=Image.new('RGBA',(S,S)); bd=ImageDraw.Draw(bg)
for y in range(S):
    t=y/S; bd.line([(0,y),(S,y)],fill=(int(10*(1-t)+6),int(40*(1-t)**1.6+9),int(150*(1-t)**1.6+16),255))
mask=Image.new('L',(S,S),0); ImageDraw.Draw(mask).rounded_rectangle([0,0,S-1,S-1],radius=190,fill=255)
im.paste(bg,(0,0),mask); d=ImageDraw.Draw(im)
# podloga / cien
d.ellipse([150,900,874,980],fill=(0,0,0,150))
# PACZKA 4x12
cx0,cy0,cx1,cy1=212,400,812,940
d.rounded_rectangle([cx0,cy0,cx1,cy1],radius=26,fill=(18,18,20,255),outline=(70,70,74,255),width=6)
gx0,gy0,gx1,gy1=cx0+34,cy0+34,cx1-34,cy1-34
d.rounded_rectangle([gx0,gy0,gx1,gy1],radius=10,fill=(34,34,37,255))
random.seed(3)
for y in range(gy0+4,gy1-2,7):
    for x in range(gx0+4+(3 if (y//7)%2 else 0),gx1-2,7):
        d.point((x,y),fill=(64,64,68,255)); d.point((x+1,y),fill=(52,52,56,255))
for i,(sx,sy) in enumerate([(0,0),(1,0),(0,1),(1,1)]):
    c=(gx0+ (gx1-gx0)*(0.27+0.46*sx), gy0+(gy1-gy0)*(0.27+0.46*sy)); r=108
    d.ellipse([c[0]-r,c[1]-r,c[0]+r,c[1]+r],fill=(22,22,24,255),outline=(8,8,8,255),width=8)
    d.ellipse([c[0]-r+18,c[1]-r+18,c[0]+r-18,c[1]+r-18],outline=(48,48,52,255),width=5)
    d.ellipse([c[0]-38,c[1]-38,c[0]+38,c[1]+38],fill=(58,58,62,255),outline=(20,20,20,255),width=4)
    d.ellipse([c[0]-22,c[1]-26,c[0]+2,c[1]-6],fill=(90,90,96,255))
# srebrna tabliczka
d.rounded_rectangle([cx0+50,cy0+46,cx0+250,cy0+92],radius=6,fill=(214,214,218,255),outline=(110,110,114,255),width=3)
try: f=ImageFont.truetype('/home/claude/w/eltronus/dystrybucja/fonts/Righteous-Regular.ttf',30)
except Exception: f=ImageFont.load_default()
d.text((cx0+150,cy0+69),"eltronus 100",font=f,fill=(14,40,120,255),anchor='mm')
# narozniki
for (x,y) in [(cx0,cy0),(cx1,cy0),(cx0,cy1),(cx1,cy1)]:
    d.ellipse([x-20,y-20,x+20,y+20],fill=(150,150,156,255),outline=(60,60,64,255),width=4)
# GLOWA
hx0,hy0,hx1,hy1=232,150,792,404
d.rounded_rectangle([hx0,hy0,hx1,hy1],radius=22,fill=(14,14,16,255),outline=(74,74,78,255),width=6)
d.rounded_rectangle([hx0+26,hy0+26,hx1-26,hy1-30],radius=8,fill=(26,26,29,255),outline=(230,230,230,255),width=3)
try: fn=ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf',40)
except Exception: fn=f
try: fi=ImageFont.truetype('/home/claude/w/eltronus/dystrybucja/fonts/Righteous-Regular.ttf',46)
except Exception: fi=fn
d.text((hx0+46,hy0+70),"NAPIERDALATOR",font=fi,fill=(245,245,245,255),anchor='lm')
# lampka
d.ellipse([hx1-98,hy0+44,hx1-50,hy0+92],fill=(70,150,255,255),outline=(0,20,90,255),width=4)
# galki
for i in range(6):
    kx=hx0+78+i*81; ky=hy0+160; r=30
    d.ellipse([kx-r-5,ky-r-5,kx+r+5,ky+r+5],fill=(6,6,6,255))
    d.ellipse([kx-r,ky-r,kx+r,ky+r],fill=(232,230,222,255),outline=(120,118,110,255),width=3)
    a=math.radians(-130+ (i*47)%260); d.line([(kx,ky),(kx+math.sin(a)*r*0.85,ky-math.cos(a)*r*0.85)],fill=(20,20,20,255),width=6)
# raczka
d.rounded_rectangle([430,128,594,154],radius=12,fill=(40,40,44,255),outline=(100,100,104,255),width=3)
# blysk niebieski za sprzetem
glow=Image.new('RGBA',(S,S),(0,0,0,0)); gd=ImageDraw.Draw(glow); gd.ellipse([120,60,904,700],fill=(40,120,255,80)); glow=glow.filter(ImageFilter.GaussianBlur(90))
base=Image.new('RGBA',(S,S),(0,0,0,0)); base.paste(bg,(0,0),mask); base=Image.alpha_composite(base,Image.composite(glow,Image.new('RGBA',(S,S),(0,0,0,0)),mask))
# naloz sprzet (im bez tla): odtworz rysunek na base
fg=im.copy(); 
# usun tlo z fg: maska = roznica - prosciej: rysowalismy na im z tlem; uzyj im jako calosc i dodaj glow pod spodem przez blend
out=Image.blend(base,im,0.82); out.putalpha(mask)
out=out.resize((512,512),Image.LANCZOS); out.save('icon_512.png')
for s in (256,64,32): out.resize((s,s),Image.LANCZOS).save(f'icon_{s}.png')
sheet=Image.new('RGBA',(900,560),(40,40,44,255)); sheet.paste(out,(20,24),out)
x=552
for s in (256,64,32):
    t=out.resize((s,s),Image.LANCZOS); sheet.paste(t,(x,24 if s==256 else (300 if s==64 else 390)),t)
sheet.save('podglad_ikony.png')
