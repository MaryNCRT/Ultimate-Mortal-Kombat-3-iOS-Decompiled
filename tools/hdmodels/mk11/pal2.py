from tex import *
import numpy as np
h=open(__import__('os').environ.get('MK11','C:/Program Files (x86)/Steam/steamapps/common/Mortal Kombat 11/')+'Asset/GEARASSETS_SHE_ScriptAssets.xxx','rb').read(0x80000)
rows=[]
for s in 'SHE_SKIN_A SHE_SKIN_B SHE_SKIN_D SHE_SKIN_E'.split():
    for k in range(len(T.ex)):
        if f'SHE_PALETTES/{s}/' in T.path(k) and T.cls(k)=='Texture2D':
            b=raw(T,k); key=b[-36:-28]
            z=h.find(key+b'\x11\0\0\0Texture_BulkData'); off=struct.unpack_from('<Q',h,z+8+4+17+4+8+8)[0]
            rows.append((T.path(k)[-20:],np.frombuffer(T.D.get(off,2048),'u1').reshape(2,256,4)))
print(len(rows),[r[0] for r in rows])
if rows:
    np.savez('pal.npz',n=np.array([r[0] for r in rows]),d=np.array([r[1] for r in rows]))
    A=np.concatenate([r[1] for r in rows]); print(A[0,:12].tolist()); Image.fromarray(A[...,[2,1,0]]).resize((1024,16*len(A)),0).save('pal.png')
