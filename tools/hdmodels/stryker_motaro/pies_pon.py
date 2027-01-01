"""pies_pon.py in out : Stryker's victory (clip 23), the feet towards where the game's own have them, half of the turn in the shin"""
import sys,json; from hdrig import *; from punos_q import m2q
r=Rig(sys.argv[1]); N=json.load(open('k_STRYKER.json'))['names']; J=lambda n:next(i for i in range(r.nb) if r.game[i]==N.index(n) and r.joint[i]); c=r.clips[23]
def ax(v,d): v=v/np.linalg.norm(v); a=np.radians(d); x,y,z=v; K=np.array([[0,-z,y],[z,0,-x],[-y,x,0]]); return (np.eye(3)+np.sin(a)*K+(1-np.cos(a))*K@K).T      # rows
for s,want in (('L',76.),('R',102.)):
    f,t,k=J('foot.'+s),J('toe.'+s),J('shin.'+s); cf,ck=c['bones'].index(f),c['bones'].index(k); m=[]
    kids=[i for i in range(r.nb) if r.par[i]==k and i!=f and i in c['bones']]
    for n in range(c['frames']):
        R,T=r.world(c,n); d=T[t]-T[f]; h=np.degrees(np.arctan2(d[2],d[0])); g=want-h
        up=np.array([0,-1.,0]) ; F=R[f]@ax(up,g); A=T[f]-T[k]; A=A if A[1]<0 else -A; S=R[k]@ax(A,g/2)
        m.append(np.degrees(np.arctan2(*((d@ax(up,g))[[2,0]])))); p=R[r.par[k]]
        c['data'][n,ck,:4]=m2q(S@p.T)
        c['data'][n,cf,:4]=m2q(F@S.T); c['data'][n,cf,4:]=(T[f]-T[k])@S.T
    print(s,'rumbo',np.round(m[::60]).tolist(),'sigue la pierna',len(kids))
r.save(sys.argv[2])
