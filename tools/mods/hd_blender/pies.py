"""his feet stay where they stand as he walks: blender -b -P pies.py -- <in.hdrig> <out.hdrig> <json> <out.blend> [kinds] [floor]
The clip goes on an armature, each foot gets a target nailed to the floor while its sole is down ([floor]: where that is, for a walk whose returning foot goes under it), the legs follow
it by inverse kinematics, and what comes out is written back in the clip."""
import bpy, sys, os, json, math, numpy as np
from mathutils import Matrix
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from hdrig import Rig
a=sys.argv[sys.argv.index('--')+1:]; r=Rig(a[0]); J=json.load(open(a[2])); kinds=[int(x) for x in (a[4] if len(a)>4 else '2,3').split(',')]
FLOOR=float(a[5]) if len(a)>5 else None
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene
def m4(R,T): m=np.eye(4); m[:3,:3]=np.asarray(R).T; m[:3,3]=T; return Matrix(m.tolist())
def rows(m): m=np.array(m); return m[:3,:3].T, m[:3,3]
def quat(R):
    q=Matrix(np.asarray(R).T.tolist()).to_quaternion(); return [q.x,q.y,q.z,q.w]
names=J['names']; jt=lambda n:[i for i,x in enumerate(names) if x==n and J['joint'][i]][0]
legs=[]
for s in 'LR':
    f=jt('foot.'+s); k=r.par[f]; chain=[f]
    while names[chain[-1]]!='hips' and r.par[chain[-1]]>=0: chain.append(int(r.par[chain[-1]]))
    legs.append(chain[:-1] if names[chain[-1]]=='hips' else chain)
print('PIERNAS',[[names[i]+str(i) for i in l] for l in legs])
arm=bpy.data.armatures.new('rig'); ob=bpy.data.objects.new('rig',arm); sc.collection.objects.link(ob); ob.rotation_euler=(math.pi/2,0,0); bpy.context.view_layer.objects.active=ob; bpy.ops.object.mode_set(mode='EDIT')
kids=[[j for j in range(r.nb) if r.par[j]==i] for i in range(r.nb)]
for i in range(r.nb):
    e=arm.edit_bones.new('b%d'%i); e.head=r.T0[i]; e.tail=r.T0[i]+np.array([0,5,0])
for i in range(r.nb):
    if r.par[i]>=0: arm.edit_bones['b%d'%i].parent=arm.edit_bones['b%d'%r.par[i]]
bpy.ops.object.mode_set(mode='POSE')
B0=[ob.data.bones['b%d'%i].matrix_local.copy() for i in range(r.nb)]; REST=[m4(r.R0[i],r.T0[i]) for i in range(r.nb)]; OFF=[REST[i].inverted()@B0[i] for i in range(r.nb)]
def reach(hip,knee,ank,want,w0):
    """two bones to `want`, the knee kept in its own plane"""
    a_,b_=np.linalg.norm(knee-hip),np.linalg.norm(ank-knee); d=want-hip; L=min(np.linalg.norm(d),(a_+b_)*.9995); u=d/np.linalg.norm(d); x=(a_*a_-b_*b_+L*L)/(2*L); n=knee-hip; n=n-u*np.dot(n,u); n/=np.linalg.norm(n); return hip+u*x+n*math.sqrt(max(0,a_*a_-x*x)),hip+u*L
def turn(u,v):
    u=u/np.linalg.norm(u); v=v/np.linalg.norm(v); from mathutils import Vector; return np.array(Vector(u).rotation_difference(Vector(v)).to_matrix()).T
def sole(R,T):
    M=np.einsum('bji,bjk->bik',r.R0,R); t=T-np.einsum('bi,bij->bj',r.T0,M); out=[]
    for l in legs:
        ff=[l[0]]+[i for i in range(r.nb) if r.par[i]==l[0]]; vs=np.isin(r.B[:,0],ff)
        v=np.zeros((vs.sum(),3))
        for k in range(4): v+=r.W[vs][:,k:k+1]*(np.einsum('vi,vij->vj',r.P[vs],M[r.B[vs][:,k]])+t[r.B[vs][:,k]])
        out.append(v)
    return out
def slip(c,W):
    N=c['frames']-1; st=c['fps']/N; S=[sole(*w) for w in W]; each=[]
    for n in range(N):
        lo=min(s[:,1].min() for s in S[n]); d=[]
        for f in (0,1): k=(S[n][f][:,1]<lo+1.5)&(S[n+1][f][:,1]<lo+2.5); d+=list(S[n+1][f][k,0]-S[n][f][k,0]+st)
        each.append(np.mean(d) if d else 0)
    return each
frame0=1
for c in r.clips:
    if c['kind'] not in kinds: continue
    N=c['frames']-1; st=c['fps']/N; W=[r.world(c,n) for n in range(N+1)]; S=[sole(*w) for w in W]; before=slip(c,W)
    low=min(s[:,1].min() for x in S for s in x) if FLOOR is None else FLOOR; new=[(R.copy(),T.copy()) for R,T in W]
    for li,l in enumerate(legs):
        ys=np.array([S[n][li][:,1].min() for n in range(N)]); on=(ys<low+3.0)&((ys>low-1.5) if FLOOR is not None else True)        # the walk goes round: N is 0 again
        step=np.zeros(N)                                                          # how far the sole goes over the floor, frame to next
        for n in range(N): A,Z=S[n][li],S[n+1][li]; k=(A[:,1]<ys[n]+1.5); step[n]=np.mean(Z[k,0]-A[k,0])+st
        still=np.abs(step)<abs(st)*.95; on=on&(still|np.roll(still,1))             # what comes back skimming the floor is not standing
        for n in range(N):                                                        # one frame alone is no step
            if on[n] and not on[n-1] and not on[(n+1)%N]: on[n]=False
        if on.all() or not on.any(): continue
        fix=np.zeros(N); start=next(n for n in range(N) if on[n] and not on[n-1]); n=start; runs=[]
        while True:                                                               # each time it stands
            run=[n%N]
            while on[(n+1)%N] and len(run)<N: n+=1; run.append(n%N)
            runs.append(run); n+=1
            while not on[n%N] and n<start+N: n+=1
            if n>=start+N: break
        for run in runs:
            g=np.concatenate([[0],-np.cumsum([step[i] for i in run[:-1]])]); g-=np.mean(g); 
            for i,x in zip(run,g): fix[i]=x
        off=[i for i in range(N) if not on[i]]                                    # in the air: from one correction to the next, eased
        for i in off:
            a_=i; na=0
            while not on[a_%N]: a_-=1; na+=1
            b_=i; nb_=0
            while not on[b_%N]: b_+=1; nb_+=1
            t=na/(na+nb_); t=t*t*(3-2*t); fix[i]=fix[a_%N]*(1-t)+fix[b_%N]*t
        lift=np.where(on,0,np.clip(low+3.5-ys,0,3.5 if FLOOR is None else 12))
        if FLOOR is not None: lift=np.where(on,low-ys,lift)                              # and clears the floor as it comes back
        print('CLIP',c['kind'],'pie',li,'pisa',on.sum(),'de',N,'correccion',fix.round(1).tolist())
        tg=bpy.data.objects.new('pie_%d_%d'%(c['kind'],li),None); tg.parent=ob; sc.collection.objects.link(tg)
        for n in range(N+1):
            R,T=new[n]; chain=l[::-1]                                             # hip first
            hip,ank=chain[0],chain[-1]; bend=[i for i in chain if names[i].startswith('shin') or names[i].startswith('calf') or 'knee' in names[i]]; knee=bend[0] if bend else chain[len(chain)//2]
            want=T[ank]+np.array([fix[n%N],lift[n%N],0]); tg.location=want; tg.keyframe_insert('location',frame=frame0+n)
            k2,a2=reach(T[hip],T[knee],T[ank],want,None)
            q1=turn(T[knee]-T[hip],k2-T[hip]); q2=turn(T[ank]-T[knee],a2-k2); h0,k0,an0=T[hip].copy(),T[knee].copy(),T[ank].copy()
            def under(i,top):
                while i>=0:
                    if i==top: return True
                    i=r.par[i]
                return False
            for i in range(r.nb):
                if under(i,ank): T[i]=T[i]+(a2-an0)                              # the foot keeps its own turn
                elif under(i,knee): R[i]=R[i]@q2; T[i]=(T[i]-k0)@q2+k2
                elif under(i,hip): R[i]=R[i]@q1; T[i]=(T[i]-h0)@q1+h0
    after=slip(c,new); print('CLIP',c['kind'],'resbala antes %.0f peor %.1f  ahora %.0f peor %.1f'%(np.abs(before).sum(),np.abs(before).max(),np.abs(after).sum(),np.abs(after).max()))
    for n,(R,T) in enumerate(new):
        for j,i in enumerate(c['bones']):
            p=r.par[i]; q,t=(quat(R[i]),T[i]) if p<0 else (quat(R[i]@R[p].T),(T[i]-T[p])@R[p].T)
            if p<0 or i in [x for l in legs for x in l] : c['data'][n,j]=[*q,*t]
        for i in range(r.nb):
            pb=ob.pose.bones['b%d'%i]; pb.matrix=m4(R[i],T[i])@OFF[i]; 
            bpy.context.view_layer.update() if False else None
        for i in sorted(range(r.nb),key=lambda i:0 if r.par[i]<0 else 1): 
            pb=ob.pose.bones['b%d'%i]; g=m4(R[i],T[i])@OFF[i]; p=r.par[i]
            pb.matrix_basis=(B0[i].inverted()@g) if p<0 else (B0[p].inverted()@B0[i]).inverted()@(m4(R[p],T[p])@OFF[p]).inverted()@g; pb.rotation_mode='QUATERNION'; pb.keyframe_insert('rotation_quaternion',frame=frame0+n); pb.keyframe_insert('location',frame=frame0+n)
    sc.timeline_markers.new({2:'ADELANTE',3:'ATRAS',4:'CARRERA'}[c['kind']],frame=frame0); frame0+=N+11
bpy.ops.object.mode_set(mode='OBJECT')
tri=np.array(J['tri']).reshape(-1,3); me=bpy.data.meshes.new('cuerpo'); me.from_pydata(r.P.tolist(),[],tri.tolist()); mo=bpy.data.objects.new('cuerpo',me); mo.parent=ob; sc.collection.objects.link(mo)
for i in range(r.nb):
    g=mo.vertex_groups.new(name='b%d'%i)
    for k in range(4):
        for v in np.where((r.B[:,k]==i)&(r.W[:,k]>0))[0]: g.add([int(v)],float(r.W[v,k]),'ADD')
mo.modifiers.new('rig','ARMATURE').object=ob; sc.frame_end=frame0
r.save(a[1]); bpy.ops.wm.save_as_mainfile(filepath=a[3]); print('HECHO')
