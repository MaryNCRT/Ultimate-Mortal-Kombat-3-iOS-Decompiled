from tex import *
import numpy as np, sys
def sheet(s,mip=1,pals=(1,)):
    g=lambda n:np.asarray(picture(find(f'{s}/Textures/{s}_{n}'),mip)[0].convert('RGBA')).astype(np.float32)
    C,I,Tn=g('Color'),g('ID'),g('Tone'); Z=np.load('pal.npz'); out=[]
    if s=='SHE_SKIN_A' and mip==3:
        for c in range(3): v,n=np.unique(I[...,c].astype(int),return_counts=True); print('ID',c,[(int(a),int(b)) for a,b in zip(v,n) if b>300])
        for c in range(3): print('Tone',c,Tn[...,c].min(),Tn[...,c].max(),Tn[...,c].mean())
    r=np.clip(np.floor(I[...,2]/16.47),0,15).astype(int); skin=r==0
    for p in pals:
        P=Z['d'][[i for i,n in enumerate(Z['n']) if n.endswith(f'{s[-6:]}/SHE_{p:03d}_CPT')][0]][0].astype(np.float32)
        x=r*16+np.clip(Tn[...,2]/255*15,0,15); a=np.floor(x).astype(int); f=(x-a)[...,None]; q=P[a,:3]*(1-f)+P[np.minimum(a+1,r*16+15),:3]*f
        o=np.where(skin[...,None],C[...,:3],np.clip(q*C[...,:3]/140,0,255)); out.append(o.astype('u1'))
    return out
if __name__=='__main__':
    sheet('SHE_SKIN_A',3)
    for s,ps in(('SHE_SKIN_A',range(1,11)),('SHE_SKIN_B',(1,2,3,5)),('SHE_SKIN_D',(1,2,3,5)),('SHE_SKIN_E',(1,))):
        for p,o in zip(ps,sheet(s,2,ps)): Image.fromarray(o).save(f'{s}_{p}.png')
    for n in('SHE_FACE_A_Color','SHE_Sclera_Color'): picture(find(n),1 if 'FACE' in n else 0)[0].convert('RGB').save(n+'.png')
    k=find('SHE_HAIR_A_Color'); w,h,f,key,*_=info(k); 
    for n in('SHE_HAIR_A_Color','SHE_HAIR_A_RPA'): 
        key=info(find(n))[3]; d=fetch('GEARASSETS_SHE_ScriptAssets',key,0,TB); dds(d,2048,2048,98).convert('RGBA').save(n+'.png')
