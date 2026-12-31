"""punos.py in out clip frame : in the game's own poses his fingers are shut as in that frame of his own, held to the hand"""
import sys; from hdrig import *
import json
r=Rig(sys.argv[1]); c=r.clips[int(sys.argv[3])]; f=int(sys.argv[4]); N=json.load(open('k_STRYKER.json'))['names']; REL=np.frombuffer(bytes(r.b[24:24+r.nb*68]),dtype=[('i','<i4',3),('rest','<f4',7),('rel','<f4',7)])['rel']
def m2q(m):
    K=np.array([[m[0,0]-m[1,1]-m[2,2],0,0,0],[m[0,1]+m[1,0],m[1,1]-m[0,0]-m[2,2],0,0],[m[0,2]+m[2,0],m[1,2]+m[2,1],m[2,2]-m[0,0]-m[1,1],0],[m[1,2]-m[2,1],m[2,0]-m[0,2],m[0,1]-m[1,0],np.trace(m)]]); w,v=np.linalg.eigh(K+np.tril(K,-1).T); q=v[:,-1]; assert np.abs(q2m(q)-m).max()<1e-3,np.abs(q2m(q)-m).max(); return q
n=0
for s in 'LR':
    g=N.index('hand.'+s); h=next(i for i in range(r.nb) if r.game[i]==g and r.joint[i]); rel={h:q2m(REL[h][:4].astype(float))}
    for i in range(h+1,r.nb):
        p=r.par[i]
        if p in rel and i in c['bones'] and (r.game[i]==g or N[r.game[i]].startswith('finger')):
            rel[i]=q2m(c['data'][f][c['bones'].index(i)][:4])@rel[p]; at=24+i*68; struct.pack_into('<3i',r.b,at,p,g,0); struct.pack_into('<4f',r.b,at+12+28,*m2q(rel[i])); n+=1
        elif p in rel: print('otro',i,N[r.game[i]])
r.save(sys.argv[2]); print('dedos',n)
