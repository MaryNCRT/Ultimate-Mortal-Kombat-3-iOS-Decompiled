"""the face's morphs as bones: the poses wanted, and bones and weights that give them (linear blend skinning fitted to examples)"""
from mesh import *
def morphs(which='SHE_FACE_A_1_MorphSet'):
    O={}
    for k in range(len(T.ex)):
        if T.cls(k)!='MorphTarget' or '/'+which+'/' not in T.path(k): continue
        b=raw(T,k); o,p=props(T,b); n,=struct.unpack_from('<I',b,p); O[T.path(k).split('/')[-1]]=(b,p+4,n)
    return O
def delta(O,name,nv):
    b,p,n=O[name]; D=np.frombuffer(b,'<f4',n*3,p).reshape(-1,3); I=np.frombuffer(b[len(b)-n*2:],'<u2',n); assert I.max()<nv; o=np.zeros((nv,3)); o[I]=D; return o
two=lambda d:{(a+s if a.endswith('_') else a):v for a,v in d.items() for s in(('l','r') if a.endswith('_') else ('',))}
POSES={ 'blink':two({'eye_blink_':1}),
 'rest':two({'brows_dn_in_':.35,'eye_squint_':.35}),
 'brow':two({'brows_dn_in_':1,'brows_dn_out_':.6,'brows_squez':.6,'eye_squint_':.5}),
 'jaw':{'jaw_drop':1},
 'Attack1':two({'brows_dn_in_':1,'brows_dn_out_':.5,'brows_squez':.7,'eye_squint_':.6,'sneer_':.7,'pull_':.45,'upr_lip_up_':.35,'lwr_lip_dn_':.35}),
 'Attack2':two({'brows_dn_in_':1,'brows_squez':.7,'eye_squint_':.4,'sneer_':.6,'jaw_drop':.6,'pull_drop_':.35}),
 'Attack3':two({'brows_dn_in_':1,'brows_squez':.8,'eye_squint_':.4,'sneer_':.7,'jaw_drop':.95,'pull_drop_':.4}),
 'Pain1':two({'eye_sqz_':.85,'brows_squez':.8,'jaw_drop':.45,'stretch_':.4}),
 'Pain2':two({'eye_blink_':.6,'brows_up_in_':.8,'jaw_drop':.6}),
 'Pain3':two({'eye_sqz_':.7,'brows_squez':.8,'jaw_drop':.3,'sneer_':.4}),
 'PainClosed':two({'eye_blink_':1,'brows_squez':.6,'frown_':.5}),
 'PainIdle':two({'eye_blink_':.55,'brows_up_in_':.6,'jaw_drop':.25}),
 'Smirk':two({'brows_dn_in_':.5,'eye_squint_':.4,'smile_r':.8,'smile_l':.35}) }
def rigid(A,B,w):
    w=w/w.sum(); a=(A*w[:,None]).sum(0); b=(B*w[:,None]).sum(0); H=(A-a).T@((B-b)*w[:,None]); U,S,V=np.linalg.svd(H); d=np.sign(np.linalg.det(V.T@U.T)); R=V.T@np.diag([1,1,d])@U.T; return R,b-R@a
import sys
NEAR=.004
def fit(V,D,K=44,rounds=14):
    """V: rest; D: poses x points x 3. Bone 0 stands still."""
    P,n=D.shape[0],len(V); mv=np.linalg.norm(D,axis=2).max(0); on=np.where(mv>.004)[0]; X=V[on]; Y=X+D[:,on]; m=len(on); rng=np.random.default_rng(3)
    F=np.c_[X*.45,D[:,on].transpose(1,0,2).reshape(m,-1)*1.6]; c=[int(np.argmax(mv[on]))]; d=((F-F[c[0]])**2).sum(1)
    while len(c)<K: i=int(np.argmax(d*(.02+mv[on]))); c.append(i); d=np.minimum(d,((F-F[i])**2).sum(1))
    C=F[c]
    for _ in range(12): l=((F[:,None]-C[None])**2).sum(2).argmin(1); C=np.stack([F[l==k].mean(0) if (l==k).any() else C[k] for k in range(K)])
    W=np.zeros((m,K+1)); W[np.arange(m),l+1]=1
    for r in range(rounds):
        R=np.zeros((P,K+1,3,3)); t=np.zeros((P,K+1,3)); R[:]=np.eye(3)
        for k in range(1,K+1):
            w=W[:,k]**2
            if w.sum()<1e-6: continue
            for p in range(P): # what the others leave to this one
                oth=np.einsum('mk,mkd->md',np.delete(W,k,1),np.einsum('kde,me->mkd',np.delete(R[p],k,0),X)+np.delete(t[p],k,0)[None]) if r else 0
                u=np.maximum(W[:,k:k+1],.03); tgt=(Y[p]-oth)/u if r else Y[p]
                R[p,k],t[p,k]=rigid(X,tgt,w+1e-9)
        G=np.einsum('pkde,me->mkpd',R,X)+t.transpose(1,0,2)[None]; G=(G-X[:,None,None]).reshape(m,K+1,-1); b=(Y-X).transpose(1,0,2).reshape(m,-1)
        # the four that serve a point best, near it
        near=np.stack([((X-(X*W[:,k:k+1]).sum(0)/max(W[:,k].sum(),1e-6))**2).sum(1) if k else np.zeros(m) for k in range(K+1)],1); cost=((G-b[:,None])**2).sum(2)+near*NEAR*(mv[on][:,None]**2+.01); cost[:,0]=-1
        s=np.argsort(cost,1)[:,:4]; g=np.take_along_axis(G,s[:,:,None],1); A=np.einsum('mid,mjd->mij',g,g)+np.eye(4)*1e-5; q=np.einsum('mid,md->mi',g,b); w=np.full((m,4),.25); st=1/(np.trace(A,axis1=1,axis2=2)[:,None]+1e-6)
        for _ in range(500):
            w=w-st*(np.einsum('mij,mj->mi',A,w)-q); u=-np.sort(-w,1); cs=np.cumsum(u,1)-1; idx=np.arange(1,5); rh=(u-cs/idx>0).sum(1); th=cs[np.arange(m),rh-1]/rh; w=np.maximum(w-th[:,None],0)
        W=np.zeros((m,K+1)); np.put_along_axis(W,s,w,1)
        err=np.linalg.norm(np.einsum('mk,mkd->md',W,G)-b,axis=1)
    full=np.zeros((n,K+1)); full[:,0]=1; full[on]=W; cen=np.stack([(X*W[:,k:k+1]).sum(0)/max(W[:,k].sum(),1e-6) for k in range(K+1)])
    e=(np.einsum('mk,mkd->md',W,G)-b).reshape(m,P,3); return full,R,t,cen,np.linalg.norm(e,axis=2)
if __name__=='__main__':
    z=np.load('SHE_FACE_A.npz'); V=z['V'].astype(float); O=morphs(); D=np.stack([sum(delta(O,a,len(V))*v for a,v in q.items()) for q in POSES.values()]); print('mayor movimiento cm',{a:np.linalg.norm(d,axis=1).max().round(2) for a,d in zip(POSES,D)})
    W,R,t,c,e=fit(V,D,44,10); print('error cm: medio',e.mean().round(4),'peor',e.max().round(3),dict(zip(POSES,e.max(0).round(2))))
    np.savez(sys.argv[3] if len(sys.argv)>3 else 'cara.npz',W=W,R=R,t=t,c=c,names=np.array(list(POSES)),D=D)
