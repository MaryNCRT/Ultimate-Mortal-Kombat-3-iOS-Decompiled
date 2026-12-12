# Noob's in-game idle (Players.c noob_idle_root / noob_idle_q, port_noob_stance)
# as poses in poses.json's form: appended as frames 1000.. (idle k)
import re,json,numpy as np,sys
# python idle_poses.py   (in the folder holding noob.json and poses.json)
import os
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','..','src','decomp','gamecode','Players.c'),encoding='utf-8').read()
def table(name,shape):
    i=src.index('static const float %s'%name);j=src.index('};',i)
    nums=[float(x) for x in re.findall(r'-?\d+\.\d+(?:e-?\d+)?|-?\d+(?=f?[,}\s])',src[src.index('=',i):j].replace('f',''))]
    return np.array(nums[:int(np.prod(shape))]).reshape(shape)
root=table('noob_idle_root',(9,3));q=table('noob_idle_q',(9,48,4))
d=json.load(open('noob.json'));par=d['parent']
tp=d['tpose']
TR=[np.array(b['R']).reshape(3,3) for b in tp];TT=[np.array(b['T']) for b in tp]
off=[None]*48
for i in range(48):
    p=par[i]
    off[i]=TT[i] if p<0 else (TT[i]-TT[p])@np.linalg.inv(TR[p])
def qm(x,y,z,w):
    xx,yy,zz=2*x*x,2*y*y,2*z*z;xy,xz,yz=2*x*y,2*x*z,2*y*z;wx,wy,wz=2*w*x,2*w*y,2*w*z
    return np.array([[1-(yy+zz),xy+wz,xz-wy],[xy-wz,1-(xx+zz),yz+wx],[xz+wy,yz-wx,1-(xx+yy)]])
pj=json.load(open('poses.json'))
pj['names'] += ['pad'] * (len(pj['poses']) - len(pj['names']))
for k in range(9):
    Rw=[None]*48;Tw=[None]*48
    for i in range(48):
        p=par[i];R=qm(*q[k][i])
        t=root[k] if i==0 else off[i]
        if p<0: Rw[i]=R;Tw[i]=t
        else: Rw[i]=R@Rw[p];Tw[i]=t@Rw[p]+Tw[p]
    pose=[list(Rw[i].ravel())+list(Tw[i]) for i in range(48)]
    while len(pj['poses'])<1000+k: pj['poses'].append(pose); pj['names'].append('pad')
    if len(pj['poses'])==1000+k: pj['poses'].append(pose); pj['names'].append('IDLE%d'%k)
    else: pj['poses'][1000+k]=pose; pj['names'][1000+k]='IDLE%d'%k
json.dump(pj,open('poses.json','w'))
print('idle frames at 1000..1008; root',root[0])
