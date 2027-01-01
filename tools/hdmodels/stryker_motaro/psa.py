import struct,sys,numpy as np
def chunks(p):
    b=open(p,'rb').read(); o=0; r={}
    while o<len(b):
        n=b[o:o+20].split(b'\0')[0].decode(); _,s,c=struct.unpack_from('<3i',b,o+20); o+=32; r[n]=(s,c,b[o:o+s*c]); o+=s*c
    return r
def psa(p):
    r=chunks(p); s,c,d=r['BONENAMES']; N=[d[i*s:i*s+64].split(b'\0')[0].decode().strip() for i in range(c)]
    s,c,d=r['ANIMINFO']; info=d[:s]; rate,=struct.unpack_from('<f',info,s-16); frames=struct.unpack_from('<i',info,s-4)[0]
    s,c,d=r['ANIMKEYS']; K=np.frombuffer(d,'<f4').reshape(-1,len(N),s//4); return N,rate,frames,K
def psk(p):
    r=chunks(p); k=[x for x in r if x.startswith('REFSKEL')][0]; s,c,d=r[k]; B=[(d[i*s:i*s+64].split(b'\0')[0].decode().strip(),struct.unpack_from('<3i7f',d,i*s+64)) for i in range(c)]; k=[x for x in r if x.startswith('RAWWEIGHTS')][0]; s,c,d=r[k]
    W=[struct.unpack_from('<f2i',d,i*s) for i in range(c)]; return B,W
