"""cara_viva.py ID in.hdrig out.hdrig : that game's own face at rest (IdleAnim) and blink (Blink), as morphs on the light model's points.
The full face of the game (LOD4, all its bones) is moved by its own animation; how far each point goes is given to the light model's nearest."""
import sys,re,glob; sys.path.insert(0,'../menu'); sys.path.insert(0,'../gancho'); from psa import *; from hdrig import *
ID,IN,OUT=sys.argv[1:4]; D='lods/MK12/Content/Disk/Kameo/'; X=f'exp_cara/MK12/Content/Disk/Kameo/{ID.title()}KAM/Facial/Expressions/'
FACE=D+{'STRYKER':'StrykerKAM/Face/001/Mesh/SK_StrykerKAM_Face001_LOD4.psk','MOTARO':'MotaroKAM/Face/Mesh/SK_MotaroKAM_Face001_LOD4.psk'}[ID]; K=10
B,W=psk(FACE); names=[b[0] for b in B]; par=[b[1][2] for b in B]; c=chunks(FACE)
P=np.frombuffer(c['PNTS0000'][2],'<f4').reshape(-1,3).astype(float); M=c['MATT0000']; mats=[M[2][i*M[0]:i*M[0]+64].split(b'\0')[0].decode() for i in range(M[1])]
V=np.frombuffer(c['VTXW0000'][2],dtype=[('p','<u4'),('uv','<f4',2),('m','u1'),('r','u1',3)]); mat=np.zeros(len(P),int); mat[V['p']]=V['m']
def con(q): return q*np.array([-1,-1,-1,1.])
def worlds(L):                       # L: bones x 7 (q, t); rows: v' = v R + T
    R=q2m(np.where(np.arange(len(L))[:,None]==0,L[:,:4],con(L[:,:4]))); T=L[:,4:].copy(); 
    for i in range(1,len(L)): R[i]=R[i]@R[par[i]]; T[i]=T[i]@R[par[i]]+T[par[i]]
    return R,T
L0=np.array([b[1][3:] for b in B],float); R0,T0=worlds(L0); head=next(i for i,n in enumerate(names) if n.lower()=='head')
print(ID,'raiz',names[:4],'padres',par[:4],'cabeza',T0[head].round(1),'cara',P.min(0).round(1),P.max(0).round(1),mats)
Wm=np.zeros((len(P),len(B))); 
for w,p,b in W: Wm[p,b]+=w
vi=np.array([x[1] for x in W]); bi=np.array([x[2] for x in W]); wi=np.array([x[0] for x in W])[:,None]
def moved(A,t):
    o=np.zeros_like(P); np.add.at(o,vi,wi*(np.einsum('vi,vij->vj',P[vi],A[bi])+t[bi])); return o
def disp(f):
    N,rate,_,Ks=psa(X+f+'.psa'); at={n:i for i,n in enumerate(N)}; ix=[at[n] for n in names]; out=[]
    for k in Ks:
        L=np.concatenate([k[ix,3:7],k[ix,:3]],1).astype(float); R,T=worlds(L)
        h=R[head].T@R0[head]; T=(T-T[head])@h+T0[head]; R=R@h      # the head still: its face alone
        A=np.einsum('bji,bjk->bik',R0,R); t=T-np.einsum('bi,bij->bj',T0,A)
        out.append(moved(A,t)-P)
    return rate,np.array(out)
rb,blink=disp('Blink'); print('Blink',blink.shape,'por cuadro',np.abs(blink).max((1,2)).round(2).tolist())
if ID=='STRYKER':
    ri,idle=disp('IdleAnim'); print('Idle max',np.abs(idle).max((1,2))[::12].round(2).tolist(),'cierre',np.abs(idle[0]-idle[-1]).max().round(3))
    lid=np.array([Wm[:,[i for i,n in enumerate(names) if 'UprLid' in n]].sum(1)>.5])[0]; z=np.linalg.norm(blink,axis=2)[:,lid].mean(1); up=blink[z.argmax()][lid]; 
    print('parpado en reposo (1 = cerrado)',((idle[:,lid]*up).sum((1,2))/(up*up).sum()).round(2)[::4].tolist())
np.savez(f'viva_{ID}.npz',P=P,mat=mat,blink=blink,idle=idle if ID=='STRYKER' else np.zeros((0,1,3)),names=names,T0=T0)
