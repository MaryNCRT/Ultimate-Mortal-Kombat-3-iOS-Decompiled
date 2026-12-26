import numpy as np,struct
z=np.load('out/geo2.npz'); names=[str(n) for n in z['names']]; MATS=['Suit','Cloth','Metal','Skin','Face','Eyes','Mouth','Hair','Horns']
def ch(i,s,n,b=b''): assert len(b)==s*n,(i,len(b),s,n); return i.encode().ljust(20,b'\0')+struct.pack('<iii',20100422,s,n)+b
P=[];C=[];F=[];RW=[];base=0; seen={}
for q in range(5):
    V,I,U,B,W,M=[z[f'{a}{q}'] for a in 'VIUBWM']; P.append(V*[1,-1,1]); uv=U[I].astype(float); uv=uv-np.floor(uv.min(1,keepdims=True)+1e-4)
    for t,(tri,m) in enumerate(zip(I,M)):
        r=[]
        for c in range(3):
            k=(int(tri[c])+base,round(uv[t,c,0],5),round(uv[t,c,1],5),int(m)); 
            if k not in seen: seen[k]=len(C); C.append(k)
            r.append(seen[k])
        F.append((*r,int(m)))
    w,i=np.nonzero(W>1e-4),None; RW+= [(float(W[a,b]),int(a)+base,int(B[a,b])) for a,b in zip(*w)]; base+=len(V)
P=np.concatenate(P); assert len(P)<=65536; print('puntos',len(P),'esquinas',len(C),'triangulos',len(F))
L=z['L']; par=z['P']; bones=b''
for i,n in enumerate(names):
    q=L[i,:4]*[1,-1,1,1]; t=L[i,4:7]*[1,-1,1]; bones+=n.encode().ljust(64,b'\0')+struct.pack('<iii',0,0,int(par[i]))+struct.pack('<7f',*q,*t)+b'\0'*16
o=ch('ACTRHEAD',0,0)+ch('PNTS0000',12,len(P),P.astype('<f4').tobytes())+ch('VTXW0000',16,len(C),b''.join(struct.pack('<iffBBH',p,u,v,m,0,0) for p,u,v,m in C))+ch('FACE3200',18,len(F),b''.join(struct.pack('<IIIBBI',*f,0,1) for f in F))
o+=ch('MATT0000',88,len(MATS),b''.join(m.encode().ljust(88,b'\0') for m in MATS))+ch('REFSKELT',120,len(names),bones)+ch('RAWWEIGHTS',12,len(RW),b''.join(struct.pack('<fii',*r) for r in RW)); open('out/SHEEVA.psk','wb').write(o)
# the face's ways, by the file's point: the second piece's, whole
f=np.load('out/face.npz'); b0=len(z['V0']); out=b''; ns=list(f.keys()); out=struct.pack('<I',len(ns))
for n in ns:
    d=f[n]*[1,1,1]; on=np.where(np.linalg.norm(d,axis=1)>.003)[0]; r=np.zeros(len(on),dtype=[('v','<u4'),('d','<f4',3)]); r['v']=on+b0; r['d']=d[on][:,[0,2,1]]; out+=n.encode().ljust(16,b'\0')+struct.pack('<I',len(on))+r.tobytes()
open('out/face.bin','wb').write(out); print({n:int((np.linalg.norm(f[n],axis=1)>.003).sum()) for n in ns})
