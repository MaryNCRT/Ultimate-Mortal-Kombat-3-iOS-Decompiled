import struct,re
from pkg import oodle,G
def table(name):
    b=open(G+'Asset/'+name+'.xxx','rb').read(0x80000); t={}
    for m in re.finditer(rb'([\s\S]{8})([\x02-\x40]\0\0\0)([A-Za-z0-9_]+)\0([\x01-\x08]\0\0\0)',b):
        n=struct.unpack('<I',m[2])[0]
        if n!=len(m[3])+1: continue
        k=struct.unpack('<I',m[4])[0]; p=m.end(); L=[struct.unpack_from('<QQQQ',b,p+i*32) for i in range(k)]
        if L[0][0]<1<<30 and L[0][2]==L[0][3]: t[m[1]]=(m[3].decode(),L)
    return t
def unpack(b):
    blk,tc,tu=struct.unpack_from('<QQQ',b,8); n=(tu+blk-1)//blk; q=32+n*16; o=b''
    for i in range(n):
        c,u=struct.unpack_from('<QQ',b,32+i*16); o+=oodle(b[q:q+c],u) if c!=u else b[q:q+c]; q+=c
    return o
def fetch(name,key,i=0,t=None):
    e=(t or table(name))[key][1][i]; f=open(G+'Asset/'+name+'.psf','rb'); f.seek(e[2]); return unpack(f.read(e[1]))
