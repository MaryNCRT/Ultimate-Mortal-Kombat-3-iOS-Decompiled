from tex import *
import numpy as np
def mesh(k):
    """positions, normals, uv, bone indices and weights, triangles by section, bones"""
    b=raw(T,k); key=[b[i:i+8] for i in range(len(b)-8) if b[i:i+8] in TB and TB[b[i:i+8]][0]=='Mesh']; d=fetch('GEARASSETS_SHE_ScriptAssets',key[-1],0,TB)
    ns,=struct.unpack_from('<I',d); S=[struct.unpack_from('<HHII',d,4+i*15) for i in range(ns)]; p=4+ns*15
    sz,ni=struct.unpack_from('<II',d,p); p+=8; w='<u2' if not d[p-9] and sz==1 else '<u2'
    I=np.frombuffer(d,'<u2',ni,p).astype(int); p+=ni*2; big=0
    _,st,n,_n=struct.unpack_from('<4I',d,p)
    if st!=12: raise Exception(('stride',st,n,sz))
    p+=16; V=np.frombuffer(d,'<f4',n*3,p).reshape(-1,3); p+=n*12
    p+=12; N=np.frombuffer(d,'<u4',n*2,p).reshape(-1,2); p+=n*8
    ks,=struct.unpack_from('<I',d,p+1); p+=13; K=np.frombuffer(d,'<u4',n*ks//4,p).reshape(n,-1).astype(np.int64); p+=n*ks
    if ks==4: print('uno por vertice',np.unique(K)[:12]); K=np.c_[K&0xff,K*0+(255<<8)] 
    nu,st=struct.unpack_from('<II',d,p); p+=16; U=np.frombuffer(d,'<f2',n*st//2,p).reshape(n,-1,2)[:,0].astype(float)
    a,c=K[:,0],K[:,1]; B=np.stack([a&1023,(a>>10)&1023,(a>>20)&1023,((a>>30)&3)|((c&255)<<2)],1); W=np.stack([(c>>8)&255,(c>>16)&255,(c>>24)&255],1).astype(float); W=np.c_[W,np.maximum(0,255-W.sum(1))]/255
    p+=n*st; q=d.find(struct.pack('<II',n,ns),p); q+=8; R=[]          # the bones of each piece
    for _ in range(ns):
        base,=struct.unpack_from('<I',d,q); q+=20; nb,=struct.unpack_from('<I',d,q); q+=4; mp=np.frombuffer(d,'<u2',nb,q); q+=nb*2+12; R.append((base,mp))
    G=np.zeros_like(B)
    for x,(base,mp) in enumerate(R):
        e=R[x+1][0] if x+1<ns else n; l=B[base:e].copy(); bad=((l>=len(mp))&(W[base:e]>0)).sum(); bad and print('fuera de tabla',x,bad); W[base:e][l>=len(mp)]=0; l[l>=len(mp)]=0; G[base:e]=mp[l]
    B=G; W/=W.sum(1,keepdims=True)
    un=lambda x:np.stack([(x>>s&1023)/511.5-1 for s in(0,10,20)],1)
    return dict(V=V,Na=un(N[:,0].astype(np.int64)),Nb=un(N[:,1].astype(np.int64)),U=U,B=B,W=W,I=I,S=np.array(S))
def bones(k):
    k=[j for j in range(k,k+6) if T.cls(j)=='Skeleton'][0]; b=raw(T,k); o,p=props(T,b); m=o['NameIndexMap'][2]; n,=struct.unpack_from('<I',m); N={}
    for i in range(n): a=struct.unpack_from('<iii',m,4+i*12); N[a[2]]=T.names[a[0]]+(f'_{a[1]-1}' if a[1] else '')
    L=np.frombuffer(b,'<f4',n*7,p+4).reshape(n,7); q=p+4+n*28; M=np.frombuffer(b,'<f4',n*16,q+4).reshape(n,4,4)
    for x in re.finditer(struct.pack('<I',n),b[q+4+n*64:]):
        at=q+4+n*64+x.start()+4
        if at+n*2<=len(b):
            P=np.frombuffer(b,'<i2',n,at)
            if (P[1:]<np.arange(1,n)).all() and (P>=0).all() and P.max()>n*.3 and (np.diff(P)!=0).any(): return [N[i] for i in range(n)],P,L,M
    return [N[i] for i in range(n)],None,L,M
def mats(k):
    b=raw(T,k); return b
if __name__=='__main__':
    for w in('SHE_SKIN_A','SHE_SKIN_B','SHE_SKIN_D','SHE_SKIN_E','SHE_FACE_A','SHE_FACE_A_EyesMouth','SHE_FACE_A_Neck','SHE_HAIR_A','SHE_HornsEarrings','SHE_FullBody','SHE_GEAR_A_001','SHE_GEAR_B_001','SHE_GEAR_C_001'):
        k=[k for k in range(len(T.ex)) if T.cls(k)=='SkeletalMesh' and T.path(k).endswith('Meshes/'+w)][0]
        try:
            m=mesh(k); n,P,L,M=bones(k); np.savez(w+'.npz',names=np.array(n),P=P if P is not None else [],L=L,M=M,**m)
            print(w,m['V'].shape,m['S'].tolist(),m['V'].min(0).round(1),m['V'].max(0).round(1),'B max',m['B'].max(),len(n),'W',m['W'].min().round(2),'I',m['I'].max(),'uv',m['U'].min().round(2),m['U'].max().round(2),'par',P is not None,'|Na|',np.linalg.norm(m['Na'],axis=1).mean().round(2),np.linalg.norm(m['Nb'],axis=1).mean().round(2))
        except Exception as e:
            import traceback; print(w,repr(e),traceback.extract_tb(e.__traceback__)[-1].line)
