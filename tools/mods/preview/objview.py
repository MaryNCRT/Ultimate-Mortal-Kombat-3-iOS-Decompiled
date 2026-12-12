# tiny textured software rasterizer for OBJ previews
import sys, os, numpy as np
from PIL import Image
def load(fn, fixed=True):
    d=os.path.dirname(fn); V=[];VT=[];F=[];mat=None;obj=None;mtl={}
    cur=None
    for l in open(fn):
        p=l.split()
        if not p: continue
        if p[0]=='mtllib':
            for m in open(os.path.join(d,' '.join(p[1:]))):
                q=m.split()
                if not q: continue
                if q[0]=='newmtl': cur=q[1]
                if q[0]=='map_Kd': mtl[cur]=' '.join(q[1:])
        elif p[0]=='v': V.append(list(map(float,p[1:4])))
        elif p[0]=='vt': VT.append(list(map(float,p[1:3])))
        elif p[0]=='o': obj=p[1]
        elif p[0]=='usemtl': mat=p[1]
        elif p[0]=='f':
            idx=[c.split('/') for c in p[1:]]
            for k in range(1,len(idx)-1):
                tri=[idx[0],idx[k],idx[k+1]]
                F.append((obj,mat,[int(t[0])-1 for t in tri],[int(t[1])-1 for t in tri]))
    texs={}
    for m,f in mtl.items():
        path=os.path.join(d,f)
        stem=f.split(' (')[0].replace('.png','')
        fx=os.path.join(d,'Fixed Textues',stem+'.png')
        if fixed and os.path.exists(fx): path=fx
        texs[m]=np.asarray(Image.open(path).convert('RGBA')).astype(np.float32)
    return np.array(V),np.array(VT),F,texs
def render(V,VT,F,texs,R,size=400,out=None,bbox=None):
    P=V@R.T
    if bbox is None:
        lo=P.min(0);hi=P.max(0)
    else: lo,hi=bbox
    s=(size-20)/max(hi[0]-lo[0],hi[1]-lo[1])
    img=np.full((size,size,3),(255,0,255),np.float32);zb=np.full((size,size),-1e9)
    X=(P[:,0]-lo[0])*s+10+ (size-20-(hi[0]-lo[0])*s)/2; Y=size-10-(P[:,1]-lo[1])*s; Z=P[:,2]
    for o,m,vi,ti in F:
        t=texs.get(m)
        x=X[vi];y=Y[vi];z=Z[vi];uv=VT[ti]
        x0,x1=int(max(0,np.floor(x.min()))),int(min(size-1,np.ceil(x.max())));y0,y1=int(max(0,np.floor(y.min()))),int(min(size-1,np.ceil(y.max())))
        if x1<x0 or y1<y0: continue
        gx,gy=np.meshgrid(np.arange(x0,x1+1)+.5,np.arange(y0,y1+1)+.5)
        den=(y[1]-y[2])*(x[0]-x[2])+(x[2]-x[1])*(y[0]-y[2])
        if abs(den)<1e-9: continue
        a=((y[1]-y[2])*(gx-x[2])+(x[2]-x[1])*(gy-y[2]))/den;b=((y[2]-y[0])*(gx-x[2])+(x[0]-x[2])*(gy-y[2]))/den;c=1-a-b
        ins=(a>=0)&(b>=0)&(c>=0)
        if not ins.any(): continue
        zz=a*z[0]+b*z[1]+c*z[2]
        u=a*uv[0,0]+b*uv[1,0]+c*uv[2,0];v=a*uv[0,1]+b*uv[1,1]+c*uv[2,1]
        if t is not None:
            h,w=t.shape[:2];tx=np.clip((u%1.0001)*w,0,w-1).astype(int);ty=np.clip(((1-v)%1.0001)*h,0,h-1).astype(int)
            col=t[ty,tx]
        else: col=np.full(gx.shape+(4,),200.)
        sub=zb[y0:y1+1,x0:x1+1];m2=ins&(zz>sub)&(col[...,3]>8)
        sub[m2]=zz[m2];im=img[y0:y1+1,x0:x1+1];im[m2]=col[...,:3][m2]
    return Image.fromarray(img.clip(0,255).astype(np.uint8))
def rotY(a):
    c,s=np.cos(a),np.sin(a);return np.array([[c,0,s],[0,1,0],[-s,0,c]])
if __name__=='__main__':
    fn=sys.argv[1];out=sys.argv[2]
    V,VT,F,T=load(fn, fixed=len(sys.argv)<4)
    ims=[render(V,VT,F,T,rotY(a*np.pi/2)) for a in range(4)]
    c=Image.new('RGB',(1600,400));[c.paste(im,(i*400,0)) for i,im in enumerate(ims)];c.save(out)
