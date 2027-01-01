"""an HD fighter's .hdrig in Blender's hands (rows: v' = v R + T, Y up)"""
import struct, numpy as np
def q2m(q):
    q=np.asarray(q,float); x,y,z,w=[q[...,i] for i in range(4)]
    return np.stack([1-2*(y*y+z*z),2*(x*y+z*w),2*(x*z-y*w),2*(x*y-z*w),1-2*(x*x+z*z),2*(y*z+x*w),2*(x*z+y*w),2*(y*z-x*w),1-2*(x*x+y*y)],-1).reshape(q.shape[:-1]+(3,3))
class Rig:
    def __init__(s,path):
        b=s.b=bytearray(open(path,'rb').read()); s.nb,s.nv,s.nc,s.nr=struct.unpack_from('<4I',b,4)
        B=np.frombuffer(bytes(b[24:24+s.nb*68]),dtype=[('i','<i4',3),('rest','<f4',7),('rel','<f4',7)])
        s.par,s.game,s.joint=B['i'].T; s.R0,s.T0=q2m(B['rest'][:,:4]),B['rest'][:,4:].astype(float)
        o=24+s.nb*68; V=np.frombuffer(bytes(b[o:o+s.nv*36]),dtype=[('p','<f4',3),('b','<u2',4),('w','<f4',4)]); s.P=V['p'].astype(float); s.B=np.where(V['b']==65535,0,V['b']).astype(int); s.W=np.where(V['b']==65535,0,V['w']).astype(float)
        o+=s.nv*36; s.clips=[]
        for _ in range(s.nc):
            k,fr,n,f=struct.unpack_from('<3If',b,o); bones=list(struct.unpack_from('<%dI'%n,b,o+16)); at=o+16+n*4
            s.clips.append(dict(kind=k,frames=fr,fps=f,bones=bones,at=at,data=np.frombuffer(bytes(b[at:at+fr*n*28]),'<f4').reshape(fr,n,7).astype(float))); o=at+fr*n*28
        s.L0=[(s.R0[i],s.T0[i]) if p<0 else (s.R0[i]@s.R0[p].T,(s.T0[i]-s.T0[p])@s.R0[p].T) for i,p in enumerate(s.par)]
    def world(s,c,n):
        R=np.zeros((s.nb,3,3)); T=np.zeros((s.nb,3)); done=set()
        def go(i):
            if i in done: return
            p=s.par[i]
            if i in c['bones']: q=c['data'][n][c['bones'].index(i)]; r,t=q2m(q[:4]),q[4:]
            else: r,t=s.L0[i]
            if p<0: R[i],T[i]=r,t
            else: go(p); R[i]=r@R[p]; T[i]=t@R[p]+T[p]
            done.add(i)
        for i in range(s.nb): go(i)
        return R,T
    def skin(s,R,T):
        M=np.einsum('bji,bjk->bik',s.R0,R); t=T-np.einsum('bi,bij->bj',s.T0,M)
        out=np.zeros_like(s.P)
        for k in range(4): out+=s.W[:,k:k+1]*(np.einsum('vi,vij->vj',s.P,M[s.B[:,k]])+t[s.B[:,k]])
        return out
    def save(s,path):
        for c in s.clips: s.b[c['at']:c['at']+c['data'].size*4]=c['data'].astype('<f4').tobytes()
        open(path,'wb').write(s.b)
