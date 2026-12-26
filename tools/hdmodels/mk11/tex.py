from props import *
T=load('GEARASSETS_SHE_ScriptAssets.xxx')
def find(w): return [k for k in range(len(T.ex)) if T.path(k).endswith(w)][0]
def start(b):
    for p in range(0,80):
        i,m,t,m2=struct.unpack_from('<4i',b,p)
        if 0<=i<len(T.names) and m==0 and 0<=t<len(T.names) and T.names[t].endswith('Property') and m2==0: return p
    return 0

from psf import table,fetch
from PIL import Image
import io
TB=table('GEARASSETS_SHE_ScriptAssets')
def info(k):
    b=raw(T,k); o,p=props(T,b); g=lambda n:struct.unpack('<i',o[n][2])[0]
    key=[v[2] for v in o.values() if v[2].__class__ is bytes and len(v[2])==8 and v[2] in TB]
    return g('SizeX'),g('SizeY'),(o.get('Format') or (0,0,b'\0'))[2][0],(key or [None])[0],o,b,p
def dds(d,w,h,dx):
    H=struct.pack('<4s7I44x',b'DDS ',124,0x1007|0x80000,h,w,len(d),1,1)+struct.pack('<2I4s5I',32,4,b'DX10',0,0,0,0,0)+struct.pack('<5I',0x1000,0,0,0,0)+struct.pack('<5I',dx,3,0,1,0)
    return Image.open(io.BytesIO(H+d))
def picture(k,mip=0):
    w,h,f,key,o,b,p=info(k); d=fetch('GEARASSETS_SHE_ScriptAssets',key,mip,TB); w>>=mip; h>>=mip
    r=len(d)/(w*h); return dds(d,w,h,{1.0:98,0.5:71}[r] if f not in FM else FM[f]),f,r
FM={}
