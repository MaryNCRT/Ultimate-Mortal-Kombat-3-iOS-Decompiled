# closeup.py -- close views of a fitted skin in chosen poses, for checking a
# skin offline before the game (port tooling).
#   python closeup.py <skin dir>/ <MODEL> out.png frame:angle:cy:half[:cx[:cz]],...
# poses.json (fighter_poses.mjs, plus idle_poses.py's frames 1000..) is read
# from the current folder.
import sys,os;sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import skinview, json, numpy as np
from PIL import Image
from objview import render, rotY
def load(d,model):
    blk=skinview.read_skin(d+model+'.skin')[0];bones,w,a,uv,idx=blk
    parts=[l.split() for l in open(d+model+'.skin.mats') if len(l.split())>=5 and not l.startswith('#')]
    texs={};tt=[None]*len(idx)
    for p in parts:
        texs[p[4]]=np.asarray(Image.open(d+p[4]).convert('RGBA')).astype(np.float32)
        for i in range(int(p[1]),int(p[1])+int(p[2])): tt[i]=p[4]
    VT=uv.reshape(-1,2).copy();VT[:,1]=1-VT[:,1]
    F=[(None,tt[i],list(idx[i]),[i*3,i*3+1,i*3+2]) for i in range(len(idx))]
    return blk,VT,F,texs
if __name__=='__main__':
    d,model,out=sys.argv[1],sys.argv[2],sys.argv[3]
    views=[tuple(map(float,v.split(':'))) for v in sys.argv[4].split(',')]  # frame:angle:cy:half
    blk,VT,F,texs=load(d,model);pj=json.load(open('poses.json'))
    ims=[]
    for v in views:
        f,an,cy,h=v[:4]
        P=skinview.pose_verts(blk,pj['poses'][int(f)]);R=rotY(np.radians(an));c=(P@R.T).mean(0)
        if len(v)>5: c[0]=(np.array([v[4],0,v[5]])@R.T)[0]
        elif len(v)>4: c[0]=v[4]
        ims.append(render(P,VT,F,texs,R,size=400,bbox=(np.array([c[0]-h,cy-h,-300]),np.array([c[0]+h,cy+h,300]))))
    C=Image.new('RGB',(400*len(ims),400))
    for i,im in enumerate(ims): C.paste(im,(i*400,0))
    C.save(out)
