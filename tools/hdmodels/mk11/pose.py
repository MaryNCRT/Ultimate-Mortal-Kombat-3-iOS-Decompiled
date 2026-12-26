# her model in a frame of the stance, faces and all, for Blender
import numpy as np,json
z=np.load('out/geo2.npz'); f=np.load('out/face.npz'); jaw=json.load(open('out/jaw.json')); s=json.load(open('out/seq.json'))['Stance']['tracks']; N=[str(n) for n in z['names']]; L=z['L'].astype(float); P=z['P']; F=20
def Q(q):
    x,y,w_,w=np.array(q)/np.linalg.norm(q); return np.array([[1-2*(y*y+w_*w_),2*(x*y-w_*w),2*(x*w_+y*w)],[2*(x*y+w_*w),1-2*(x*x+w_*w_),2*(y*w_-x*w)],[2*(x*w_-y*w),2*(y*w_+x*w),1-2*(x*x+y*y)]])
def chain(l):
    R=[];T=[]
    for i in range(len(N)):
        r=Q(l[i,:4]); t=l[i,4:7]
        if i: t=T[P[i]]+R[P[i]]@t; r=R[P[i]]@r
        R.append(r);T.append(t)
    return np.array(R),np.array(T)
R0,T0=chain(L); l=L.copy()
at=lambda k:min(k,key=lambda q:abs(q[0]-F))[1]
for i,n in enumerate(N):
    if n in s:
        if 'rot' in s[n]: l[i,:4]=at(s[n]['rot'])
        if 'pos' in s[n] and n=='Hips' : l[i,4:7]=at(s[n]['pos'])
j=N.index('Jaw'); l[j,:4]=jaw['rest']['q']; l[j,4:7]=jaw['rest']['t']
R,T=chain(l); out={}
for q in range(5):
    V=z[f'V{q}'].astype(float); V=V+f['rest'] if q==1 else V; Y=np.zeros_like(V)
    for k in range(4):
        b=z[f'B{q}'][:,k]; w=z[f'W{q}'][:,k][:,None]; Y+=w*(np.einsum('nij,nj->ni',R[b]@R0[b].transpose(0,2,1),V-T0[b])+T[b])
    out[f'V{q}']=Y
    for a in'IUM': out[a+str(q)]=z[a+str(q)]
print('cabeza',T[N.index('Head')].round(1),'mira',(R[N.index('Head')]@R0[N.index('Head')].T@[1,0,0]).round(2)); np.savez('out/pose.npz',**out)
