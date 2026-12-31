"""cara_pon.py ID in.hdrig light.psk out.hdrig : viva_ID.npz as morphs of the fighter's file (needs cara_viva.py before)"""
import sys; sys.path.insert(0,'../menu'); sys.path.insert(0,'../gancho'); from psa import *; from hdrig import *
ID,IN,LIGHT,OUT=sys.argv[1:5]; Z=np.load(f'viva_{ID}.npz'); r=Rig(IN); names=[str(x) for x in Z['names']]; LB=[b[0] for b in psk(LIGHT)[0]]; assert len(LB)==r.nb,(len(LB),r.nb)
pair=[(i,names.index(n)) for i,n in enumerate(LB) if n in names and (n.endswith('_lod') or n in('Head','Neck'))]; a=Z['T0'][[j for _,j in pair]]; b=r.T0[[i for i,_ in pair]]
ca,cb=a.mean(0),b.mean(0); U,S,Vt=np.linalg.svd((a-ca).T@(b-cb)); E=np.diag([1,1,np.sign(np.linalg.det(U@Vt))]); det=np.linalg.det(U@Vt); Q=U@(np.eye(3) if det<0 else np.eye(3))@Vt; s=S.sum()/((a-ca)**2).sum()
print(ID,'huesos par',len(pair),'escala',round(s,4),'det',round(float(det),2),'error',np.linalg.norm((a-ca)@Q*s+cb-b,axis=1).max().round(3))
P=(Z['P']-ca)@Q*s+cb; head=LB.index('Head')
sub=set(); 
for i in range(r.nb):
    p=i
    while p>=0 and p!=head: p=r.par[p]
    if p==head: sub.add(i)
on=np.array([sum(w for w,b_ in zip(W,B) if b_ in sub) for W,B in zip(r.W,r.B)]); cand=np.where(on>.3)[0]; X=r.P[cand]
import json; TR=np.array(json.load(open(f'tri_{ID}.json'))).reshape(-1,3); at={'STRYKER':((29135,29567),(29567,30266)),'MOTARO':((25282,25714),(25714,26414))}[ID]
kind=np.zeros(r.nv,int); kind[TR[at[0][0]:at[0][1]].ravel()]=1; kind[TR[at[1][0]:at[1][1]].ravel()]=2; kind=kind[cand]      # eyes, teeth; the rest his skin
KF=np.array({'STRYKER':[0,1,1,2],'MOTARO':[0,1,1,0,3,2]}[ID])[Z['mat']]
d=np.empty((len(X),4)); ix=np.empty((len(X),4),int)
for w in range(3):
    me=np.where(kind==w)[0]; his=np.where(KF==w)[0]; print('  clase',w,len(me),len(his))
    for q in range(0,len(me),1500):
        D=((X[me[q:q+1500],None]-P[his][None])**2).sum(2); j=np.argpartition(D,4,1)[:,:4]; ix[me[q:q+1500]]=his[j]; d[me[q:q+1500]]=np.sqrt(np.take_along_axis(D,j,1))
    print('   cerca',np.percentile(d[me].min(1),[10,50,90]).round(2))
near=d.min(1); print('puntos de la cabeza',len(X),'cerca',np.percentile(near,[50,90,99]).round(2))
wt=1/(d+.02)**2; wt/=wt.sum(1,keepdims=True); fade=np.clip((2.2-near)/1.0,0,1)
if ID=='STRYKER': F=Z['idle']; F=F-F[0]; ramp=np.linspace(0,1,len(F))[:,None,None]; F=F-ramp*F[-1]      # the loop meets itself
else:
    b0=Z['blink']-Z['blink'][0]; b0=b0-np.linspace(0,1,len(b0))[:,None,None]*b0[-1]; F=np.zeros((241,)+b0.shape[1:],'f4'); F[150:150+len(b0)]=b0
G=(F@Q*s)[:,ix]; G=(G*wt[None,:,:,None]).sum(2)*fade[None,:,None]; n=len(F)
A=G.reshape(n,-1); u,S,Vt=np.linalg.svd(A,full_matrices=False); K=min(10,int((S>S[0]*.01).sum())); C=u[:,:K]*S[:K]; err=np.abs(C@Vt[:K]-A).max(); print('piezas',K,'error',err.round(3),'de',np.abs(A).max().round(2))
low=C.min(0); C2=C-low; top=C2.max(0); base=low@Vt[:K]; M=[base]+[Vt[k]*top[k] for k in range(K)]; H=np.concatenate([np.ones((n,1)),C2/top],1)
print('comprueba',np.abs(H@np.array(M)-A).max().round(3))
b=r.b; nb=r.nb; new=len(M); at0=24; bend=24+nb*68; hb=bytes(b[24+head*68:24+head*68+68]); bone=struct.pack('<3i',head,int(r.game[head]),0)+hb[12:]
out=bytearray(b[:24]); struct.pack_into('<I',out,4,nb+new); out+=b[24:bend]+bone*new; vend=bend+r.nv*36; out+=b[bend:vend]; end=vend
for c in r.clips:
    st=c['at']-16-4*len(c['bones']); en=c['at']+c['data'].size*4
    if c['kind']==1:
        L=c['data'][0]; row=np.zeros((n,len(L)+new,7),'<f4'); row[:,:len(L)]=L; row[:,len(L):,3]=1; row[:,len(L):,4]=H
        out+=struct.pack('<3If',1,n,len(L)+new,60.)+struct.pack('<%dI'%(len(L)+new),*c['bones'],*range(nb,nb+new))+row.tobytes()
    else: out+=b[st:en]
    end=en
tail=b[end:end+r.nr*12+8+r.nv]; assert len(b)-end-len(tail)<4,(len(b),end,len(tail)); out+=tail
while len(out)%4: out+=b'\0'
out+=b'MRPH'+struct.pack('<I',new)
for k,m in enumerate(M):
    m=m.reshape(-1,3); o=np.where(np.linalg.norm(m,axis=1)>.004)[0]; rec=np.zeros(len(o),dtype=[('v','<u4'),('d','<f4',3)]); rec['v']=cand[o]; rec['d']=m[o]; out+=struct.pack('<ifI',nb+k,1.,len(o))+rec.tobytes()
open(OUT,'wb').write(out); q=Rig(OUT); print('hecho',len(b),'->',len(out),q.nb,[(c['kind'],c['frames']) for c in q.clips if c['kind']==1])
np.savez(f'puesta_{ID}.npz',cand=cand,G=G)
