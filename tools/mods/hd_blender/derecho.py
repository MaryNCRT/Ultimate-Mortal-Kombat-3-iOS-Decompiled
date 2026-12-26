"""his own stance and walk at the height the game's fighter has, nothing stretched: python derecho.py <in.hdrig> <out.hdrig> <json> <height> [kinds]
A model that crouches is raised by what it has: the back a few degrees straighter, the arms kept as he holds them, and
his feet closer together, so that his hips go up on them; the same in every frame, so the clip moves as it did, and a
walk's step is as much shorter as the way it covers. [back]: degrees, 10"""
import sys, os, json, math, numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from hdrig import Rig
a=sys.argv[1:]; r=Rig(a[0]); J=json.load(open(a[2])); want=float(a[3]); kinds=[int(x) for x in (a[4] if len(a)>4 else '0,2,3').split(',')]
lean=math.radians(float(a[5]) if len(a)>5 else 10); names=J['names']; jt=lambda n:[i for i,x in enumerate(names) if x==n and J['joint'][i]][0]
hips=jt('hips'); kids=[[j for j in range(r.nb) if r.par[j]==i] for i in range(r.nb)]
def under(i): return [i]+[x for k in kids[i] for x in under(k)]
def up(i):
    c=[i]
    while r.par[c[-1]]>=0: c.append(int(r.par[c[-1]]))
    return c
n_=jt('neck'); head=next(i for i in range(r.nb) if r.par[i]==n_ and names[i] in ('neck','head')); spine=[i for i in up(head) if hips in up(i) and i!=hips][::-1]; neck=spine[-2:]; back=spine[:-2] or spine[:1]
legs=[]
for s in 'LR':
    f=jt('foot.'+s); c=[i for i in up(f) if hips in up(i) and i!=hips][::-1]; sh=[i for i in c[1:-1] if any(k in names[i] for k in ('shin','calf','knee','leg.lower'))]; legs.append((c[0],sh[0] if sh else c[len(c)//2],f))
print('espalda',[(i,names[i]) for i in back],'cuello',[(i,names[i]) for i in neck],'piernas',[[names[i] for i in l] for l in legs])
def rot(u,v):
    u=u/np.linalg.norm(u); v=v/np.linalg.norm(v); w=np.cross(u,v); c=u@v; K=np.array([[0,-w[2],w[1]],[w[2],0,-w[0]],[-w[1],w[0],0]]); return (np.eye(3)+K+K@K/(1+c)).T
def about(R,T,i,q,at):
    for k in under(i): R[k]=R[k]@q; T[k]=(T[k]-at)@q+at
arms=[jt('upperarm.L'),jt('upperarm.R')]
def pose(W,d,th,s):
    R,T=W[0].copy(),W[1].copy(); m=(T[legs[0][0]][0]+T[legs[1][0]][0])/2; feet=[np.array([m+(T[l[2]][0]-m)*s,T[l[2]][1],T[l[2]][2]]) for l in legs]; fr=[R[l[2]].copy() for l in legs]; T+= [0,d,0]
    for l,want_,fR in zip(legs,feet,fr):
        h,k,f=l; A,B=np.linalg.norm(T[k]-T[h]),np.linalg.norm(T[f]-T[k]); u=want_-T[h]; L=min(np.linalg.norm(u),(A+B)*.998); u/=np.linalg.norm(u); x=(A*A-B*B+L*L)/(2*L); n=T[k]-T[h]; n=n-u*(n@u); n/=np.linalg.norm(n); k2=T[h]+u*x+n*math.sqrt(max(0,A*A-x*x)); f2=T[h]+u*L
        about(R,T,h,rot(T[k]-T[h],k2-T[h]),T[h].copy()); about(R,T,k,rot(T[f]-T[k],f2-T[k]),T[k].copy()); about(R,T,f,R[f].T@fR,T[f].copy())
    c,s=math.cos(th/len(back)),math.sin(th/len(back)); q=np.array([[c,s,0],[-s,c,0],[0,0,1]])
    for i in back: about(R,T,i,q,T[i].copy())
    c,s=math.cos(-th/len(neck)),math.sin(-th/len(neck)); q=np.array([[c,s,0],[-s,c,0],[0,0,1]])     # he still looks where he looked
    for i in neck: about(R,T,i,q,T[i].copy())
    c,s_=math.cos(-th),math.sin(-th); q=np.array([[c,s_,0],[-s_,c,0],[0,0,1]])
    for i in arms: about(R,T,i,q,T[i].copy())
    return R,T
tall=lambda W: np.mean([np.ptp(r.skin(*w)[:,1]) for w in W])
def q_(R):
    w=math.sqrt(max(0,1+R[0,0]+R[1,1]+R[2,2]))/2
    if w>.05: return [(R[1,2]-R[2,1])/(4*w),(R[2,0]-R[0,2])/(4*w),(R[0,1]-R[1,0])/(4*w),w]
    M=R.T; V,U=np.linalg.eigh(np.array([[M[0,0]-M[1,1]-M[2,2],0,0,0],[M[0,1]+M[1,0],M[1,1]-M[0,0]-M[2,2],0,0],[M[0,2]+M[2,0],M[1,2]+M[2,1],M[2,2]-M[0,0]-M[1,1],0],[M[2,1]-M[1,2],M[0,2]-M[2,0],M[1,0]-M[0,1],M.trace()]])/3); return U[:,-1].tolist()
for c in r.clips:
    if c['kind'] not in kinds: continue
    W=[r.world(c,n) for n in range(c['frames'])]; some=W[::max(1,len(W)//12)]; h0=tall(some)
    def room(w,s):
        out=[]; m=(w[1][legs[0][0]][0]+w[1][legs[1][0]][0])/2
        for h,k,f in legs:
            L=(np.linalg.norm(w[1][k]-w[1][h])+np.linalg.norm(w[1][f]-w[1][k]))*.985; u=w[1][h]-w[1][f]; out.append(math.sqrt(max(0,L*L-(w[1][h][0]-m-(w[1][f][0]-m)*s)**2-u[2]**2))-u[1])
        return min(out)
    for s in np.arange(1,.55,-.02):                                             # the widest step that is tall enough
        d=max(0,np.percentile([room(w,s) for w in W],10)); h=tall([pose(w,d,lean,s) for w in some])
        if h>=want: d-=min(d,h-want); break
    th=lean; new=[pose(w,d,th,s) for w in W]
    if c['kind'] in (2,3,4): c['fps']*=s; r.b[c['at']-4*len(c['bones'])-4:c['at']-4*len(c['bones'])]=np.float32(c['fps']).tobytes()
    print('CLIP',c['kind'],'alto %.1f -> %.1f (pide %.1f)'%(h0,tall(new[::max(1,len(W)//12)]),want),'cadera +%.1f'%d,'pies x%.2f'%s,'espalda %.0f grados'%math.degrees(th),'suelo %.1f..%.1f'%(lambda y:(min(y),max(y)))([r.skin(*w)[:,1].min() for w in new[::6]]))
    for n,(R,T) in enumerate(new):
        for j,i in enumerate(c['bones']):
            p=r.par[i]; q,t=(q_(R[i]),T[i]) if p<0 else (q_(R[i]@R[p].T),(T[i]-T[p])@R[p].T); o=c['data'][n,j,:4]; q=np.array(q); c['data'][n,j]=[*(q if q@o>=0 else -q),*t]
r.save(a[1])
