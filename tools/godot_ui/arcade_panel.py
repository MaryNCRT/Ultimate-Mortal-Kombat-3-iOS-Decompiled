# arcade_panel.py: the arcade panel's marble, button and stick, made here (no picture taken from anywhere)
import numpy as np
from PIL import Image, ImageFilter, ImageDraw
rng=np.random.default_rng(11)
W,H=1760,690
def noise(w,h,cell,seed):
    r=np.random.default_rng(seed); a=r.random((h//cell+4,w//cell+4)).astype(np.float32)
    im=Image.fromarray(a).resize(((w//cell+4)*cell,(h//cell+4)*cell),Image.BICUBIC)
    return np.asarray(im)[cell:cell+h,cell:cell+w]-0.5
def fbm(w,h,cell,seed,n=6):
    s=np.zeros((h,w),np.float32); k=1.0
    for i in range(n):
        s+=noise(w,h,max(cell>>i,2),seed+i)*k; k*=0.5
    return s
yy,xx=np.mgrid[0:H,0:W].astype(np.float32)
w1=fbm(W,H,260,1)*340; w2=fbm(W,H,200,20)*340
def warp(a,dx,dy): return a[np.clip((yy+dy).astype(int),0,H-1),np.clip((xx+dx).astype(int),0,W-1)]
ridge=lambda n,p:np.clip(1-np.abs(n)*p,0,1)
v1=warp(ridge(fbm(W,H,330,40,4),9),w1*.5,w2*.5)**2.2
v2=warp(ridge(fbm(W,H,170,60,4),13),w2*.4,w1*.4)**2.5
cloud=fbm(W,H,300,80)
base=0.90+cloud*0.10+fbm(W,H,24,90,3)*0.035
g=base-v1*0.15*np.clip(.6+cloud*1.6,0.1,1.2)-v2*0.08
col=np.stack([g*1.0,g*0.985,g*0.955],-1); col-=np.stack([v1*0,v1*.012,v1*.03],-1)
# black marble with worn gold in its veins: nothing white (Mary)
dark=0.085+cloud*0.045+fbm(W,H,24,90,3)*0.018
gv=v1*np.clip(.55+cloud*1.5,.1,1.1); hv=v2*.45*np.clip(.5+cloud,.1,1)
col=np.stack([dark*1.12+gv*.34+hv*.16,dark*.94+gv*.215+hv*.10,dark*.88+gv*.095+hv*.06],-1)
im=Image.fromarray((np.clip(col,0,1)*255).astype(np.uint8))
# cracks
def crack(x,y,ang,long,wide,d,dl,deep=0):
    pts=[(x,y)]; n=int(long/9)
    a=ang
    for i in range(n):
        a=ang+ (a-ang)*.72+rng.normal(0,.42); x+=np.cos(a)*9; y+=np.sin(a)*9; pts.append((x,y))
        if deep<2 and rng.random()<.055: crack(x,y,a+rng.choice([-1,1])*rng.uniform(.5,1.1),long*(1-i/n)*.45,wide*.55,d,dl,deep+1)
    for i in range(len(pts)-1):
        w=max(1,int(round(wide*2*(1-i/len(pts))**.7)))
        dl.line([(pts[i][0]*2+3,pts[i][1]*2+3),(pts[i+1][0]*2+3,pts[i+1][1]*2+3)],fill=210,width=w)
        d.line([(pts[i][0]*2,pts[i][1]*2),(pts[i+1][0]*2,pts[i+1][1]*2)],fill=235,width=w)
dk=Image.new('L',(W*2,H*2),0); lt=Image.new('L',(W*2,H*2),0); d=ImageDraw.Draw(dk); dl=ImageDraw.Draw(lt)
for c in [(300,0,1.75,330,3.2),(1310,0,1.9,300,2.8),(1760,300,2.9,360,2.8),(0,560,-.5,300,2.4),(1180,690,-1.35,210,2.4),(620,690,-1.9,150,2.0)]: crack(*c,d,dl)
dk=dk.resize((W,H),Image.LANCZOS); lt=lt.resize((W,H),Image.LANCZOS)
im=Image.composite(Image.new('RGB',(W,H),(96,66,40)),im,lt.point(lambda v:v*6//10))
im=Image.composite(Image.new('RGB',(W,H),(10,6,5)),im,dk.filter(ImageFilter.GaussianBlur(3)).point(lambda v:v*5//10))
im=Image.composite(Image.new('RGB',(W,H),(3,2,2)),im,dk)
# blood at the edges
bl=Image.new('L',(W*2,H*2),0); d=ImageDraw.Draw(bl)
for cx,cy,n,sp in [(25,90,90,95),(1735,140,110,90),(40,640,70,90),(1720,640,60,90),(880,680,30,70),(1700,20,40,70),(560,8,18,50)]:
    for i in range(n):
        x=cx+rng.normal(0,sp*.55); y=cy+rng.normal(0,sp); r=abs(rng.normal(0,1.9))+.5
        if rng.random()<.05: r*=2.6
        e=1+rng.random()*.9
        d.ellipse([(x-r)*2,(y-r*e)*2,(x+r)*2,(y+r*e)*2],fill=int(rng.uniform(150,245)))
bl=bl.resize((W,H),Image.LANCZOS)
im=Image.composite(Image.new('RGB',(W,H),(128,8,6)),im,bl)
a=np.asarray(im).astype(np.float32)
e=np.minimum(np.minimum(xx,W-xx),np.minimum(yy,H-yy)); a*= (0.66+0.34*np.clip(e/120,0,1)**.6)[...,None]
im=Image.fromarray(np.clip(a,0,255).astype(np.uint8)); im.save('godot/ui/marble.jpg',quality=90)
# the button, in grey to be tinted: a ring lit from above, a well, a black disc
N=512; y,x=np.mgrid[0:N,0:N].astype(np.float32); x=(x+.5)/N*2-1; y=(y+.5)/N*2-1; r=np.hypot(x,y)
def st(a,b,v): t=np.clip((v-a)/(b-a),0,1); return t*t*(3-2*t)
up=-y/np.maximum(r,1e-3); side_=-x/np.maximum(r,1e-3); px=.006
t=np.clip((r-.63)/(.94-.63),0,1); slope=np.cos(t*np.pi)   # +1 faces in, -1 faces out
n=-slope*(up*.85+side_*.35)
lit=.70+.30*n
spec=np.clip(1-np.abs(t-.62)*5,0,1)*np.clip(up*.9+side_*.5,0,1)**5
v=lit; v=np.where(r<.63,.02+.05*np.clip(-y,0,1),v)
ring=np.clip(1-np.abs(r-.63)/.02,0,1); v=v*(1-ring*.75); v=v*(1-.7*st(.90,.945,r))
al=1-st(.95,.965,r)
rgb=np.stack([v]*3,-1); out=np.dstack([rgb,al]); Image.fromarray((np.clip(out,0,1)*255).astype(np.uint8)).resize((256,256),Image.LANCZOS).save('godot/ui/arcade_button.png')
Image.fromarray((np.clip(np.dstack([np.ones_like(rgb)*[1,1,1],spec*.75*al]),0,1)*255).astype(np.uint8)).resize((256,256),Image.LANCZOS).save('godot/ui/arcade_shine.png')
# the stick: a red ball over its black washer
b=.56; z=np.sqrt(np.clip(1-(r/b)**2,0,1)); nx,ny=x/b,y/b
l=np.clip(nx*-.35+ny*-.62+z*.70,0,1); red=np.stack([.16+.80*l,.01+.05*l,.01+.045*l],-1)
h=np.clip(nx*-.28+ny*-.50+z*.82,0,1)**38; red+=h[...,None]*[.55,.45,.42]
w=np.stack([.035+.05*np.clip(up,0,1)*np.clip(1-np.abs(r-.90)*14,0,1)]*3,-1); w*= (1-.6*np.clip(1-np.abs(np.hypot(x-.02,y-.07)-b)/.16,0,1))[...,None]
m=1-st(b-px,b+px,r); rgb=red*m[...,None]+w*(1-m[...,None])
Image.fromarray((np.clip(np.dstack([rgb,al]),0,1)*255).astype(np.uint8)).resize((256,256),Image.LANCZOS).save('godot/ui/arcade_stick.png')
