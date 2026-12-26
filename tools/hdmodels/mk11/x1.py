from mesh import *
P=lambda w:[k for k in range(len(T.ex)) if T.cls(k)=='SkeletalMesh' and T.path(k).endswith('Meshes/'+w)][0]
def Q(q):
    x,y,z,w=q/np.linalg.norm(q); return np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
for w in('SHE_HornsEarrings',):
    k=P(w); m=mesh(k); n,p,L,M=bones(k); np.savez(w+'.npz',names=np.array(n),P=p,L=L,M=M,**m); print(w,m['V'].min(0),m['V'].max(0),[n[i] for i in np.unique(m['B'][m['W']>0])],m['U'].min(),m['U'].max())
z=np.load('SHE_SKIN_E.npz'); n=[str(x) for x in z['names']]; L=z['L']; M=z['M']; p=z['P']; print(n[:4],L[:3],M[1],p[:12])
for conj in(1,-1):
    R=[];X=[]
    for i in range(len(n)):
        q=L[i,:4].astype(float).copy(); q[:3]*=conj; r=Q(q); t=L[i,4:]
        if i==0: R.append(r);X.append(t)
        else: R.append(R[p[i]]@r); X.append(X[p[i]]+R[p[i]]@t)
    e=0;e2=0
    for i in range(len(n)):
        m=M[i]; e=max(e,np.abs(np.r_[X[i],1]@m-[0,0,0,1]).max()); e2=max(e2,np.abs(m[3,:3]-X[i]).max())
    print('conj',conj,'inversa',e,'directa',e2,{a:X[n.index(a)].round(1).tolist() for a in('Hips','Head','LeftHand','LeftLowHand','LeftFoot')})
from tex import *
for a in('SHE_SKIN_E_Norm','SHE_SKIN_E_RMA','SHE_FACE_A_Norm','SHE_FACE_A_RMA','SHE_HAIR_A_RPA'):
    try: im=picture(find(a),2)[0]; q=np.asarray(im.convert('RGBA')); print(a,info(find(a))[:3],q.reshape(-1,4).mean(0).round(),q.reshape(-1,4).std(0).round())
    except Exception as e: print(a,repr(e),info(find(a))[:3])
print([T.path(j)[-60:]+str(info(j)[:3]) for j in range(len(T.ex)) if T.cls(j)=='Texture2D' and re.search('Horn|Earr|Sclera|Mouth|EYE|Teeth|Iris',T.path(j),re.I)])
