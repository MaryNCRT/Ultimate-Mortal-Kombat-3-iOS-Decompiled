# skinview.py -- reads a .skin and poses it on a frame of poses.json; as a script,
# a contact sheet: python skinview.py X.skin X.skin.mats poses.json f1,f2 out.png [angles]
import sys,os,json,struct,numpy as np
from PIL import Image
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from objview import render, rotY
def read_skin(path,counted=True):
    b=open(path,'rb').read();o=0
    nb=struct.unpack_from('<i',b,0)[0];o=4
    blocks=[]
    for _ in range(nb):
        nv,nt=struct.unpack_from('<ii',b,o);o+=8
        bones=np.frombuffer(b,np.uint8,nv*4,o).reshape(nv,4);o+=nv*4
        w=np.frombuffer(b,np.uint16,nv*4,o).reshape(nv,4)/65536;o+=nv*8
        a=np.frombuffer(b,np.float32,nv*24,o).reshape(nv,24);o+=nv*96
        uv=np.frombuffer(b,np.float32,nt*6,o).reshape(nt,3,2);o+=nt*24
        idx=np.frombuffer(b,np.uint16,nt*3,o).reshape(nt,3);o+=nt*6
        blocks.append((bones,w,a[:,:12].reshape(nv,4,3),uv,idx))
    return blocks
def pose_verts(blk,pose):
    bones,w,a,uv,idx=blk;nv=len(bones);P=np.zeros((nv,3))
    for k in range(4):
        for i in range(nv):
            bb=bones[i,k]
            if bb==255 or w[i,k]<=0: continue
            R=np.array(pose[bb][:9]).reshape(3,3);T=np.array(pose[bb][9:])
            P[i]+=a[i,k]@R+w[i,k]*T
    return P
if __name__=='__main__':
    skin,mats,poses,frames,out=sys.argv[1],sys.argv[2],sys.argv[3],sys.argv[4],sys.argv[5]
    d=os.path.dirname(skin);blk=read_skin(skin)[0]
    texs={};F=[]
    parts=[l.split() for l in open(mats) if len(l.split())>=5 and not l.startswith('#')]
    pj=json.load(open(poses))
    bones,w,a,uv,idx=blk
    tri_tex=[None]*len(idx)
    for p in parts:
        t=np.asarray(Image.open(os.path.join(d,p[4])).convert('RGBA')).astype(np.float32)
        texs[p[4]]=t
        for i in range(int(p[1]),int(p[1])+int(p[2])): tri_tex[i]=p[4]
    VT=uv.reshape(-1,2).copy();VT[:,1]=1-VT[:,1]
    F=[(None,tri_tex[i],list(idx[i]),[i*3,i*3+1,i*3+2]) for i in range(len(idx))]
    fl=[int(x) for x in frames.split(',')];angs=[float(x) for x in sys.argv[6].split(',')] if len(sys.argv)>6 else [0]
    ims=[]
    for f in fl:
        P=pose_verts(blk,pj['poses'][f])
        for an in angs: ims.append(render(P,VT,F,texs,rotY(np.radians(an)),size=300,bbox=(np.array([-110,-5,-200]),np.array([110,200,200]))))
    c=Image.new('RGB',(300*len(ims),300))
    for i,im in enumerate(ims): c.paste(im,(i*300,0))
    c.save(out)
