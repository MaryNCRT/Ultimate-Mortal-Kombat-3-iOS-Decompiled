# pkg.py: opens a Mortal Kombat 11 package of the installed game, read only
import struct,ctypes,collections
G=__import__('os').environ.get('MK11','C:/Program Files (x86)/Steam/steamapps/common/Mortal Kombat 11/')
oo=None
def oodle(b,n):
    global oo
    if oo is None: oo=ctypes.WinDLL(G+'Binaries/Retail/oo2core_5_win64.dll').OodleLZ_Decompress; oo.restype=ctypes.c_int64; oo.argtypes=[ctypes.c_char_p,ctypes.c_int64,ctypes.c_char_p,ctypes.c_int64]+[ctypes.c_int]*3+[ctypes.c_void_p,ctypes.c_int64,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_int64,ctypes.c_int]
    o=ctypes.create_string_buffer(n); r=oo(b,len(b),o,n,1,0,0,None,0,None,None,None,0,3)
    if r!=n: raise Exception(f'oodle {r} of {n}, starts {b[:8].hex()}')
    return o.raw
class Pkg:
    def __init__(s,name):
        s.f=open(G+'Asset/'+name if '/' not in name else name,'rb'); h=s.f.read(0x20000)
        assert h[:4]==bytes.fromhex('c1832a9e'); s.ver=struct.unpack_from('<HH',h,4)
        p=0x14; assert h[p:p+4]==b'MK11'; p+=4+4+4+4   # MK11, P, 0x448, MAIN
        s.flags,=struct.unpack_from('<I',h,p); p+=4
        s.N=struct.unpack_from('<IQ',h,p); s.X=struct.unpack_from('<IQ',h,p+12); s.I=struct.unpack_from('<IQ',h,p+24); p+=36
        s.head=h[:p]; s.p=p; s.h=h
def chunks(s):
    h=s.h; p=s.h.index(b'\x0b\0\0\0HeaderData')-4; n,=struct.unpack_from('<I',h,p); p+=4; s.sec=[]; s.ch=[]
    for _ in range(n):
        l,=struct.unpack_from('<I',h,p); nm=h[p+4:p+4+l-1 if h[p+3+l]==0 else p+4+l].decode('latin1'); p+=4+l
        uo,us,co,cs,k=struct.unpack_from('<QQQQI',h,p); p+=36; s.sec.append((nm,uo,us,co,cs,k))
        for _ in range(k): s.ch.append(struct.unpack_from('<QQQQ',h,p)); p+=32
    s.end=p

class Data:
    """the package unpacked, chunk by chunk as it is asked for"""
    def __init__(s,P): s.P=P; s.c={}
    def chunk(s,k):
        if k not in s.c:
            uo,us,co,cs=s.P.ch[k]; s.P.f.seek(co); b=s.P.f.read(cs); assert b[:4]==bytes.fromhex('c1832a9e')
            blk,tc,tu=struct.unpack_from('<QQQ',b,8); n=(tu+blk-1)//blk; q=32; L=[struct.unpack_from('<QQ',b,q+i*16) for i in range(n)] ; q=32+n*16; o=b''
            for c,u in L: o+=oodle(b[q:q+c],u) if c!=u else b[q:q+c]; q+=c
            s.c[k]=o
        return s.c[k]
    def get(s,at,n):
        o=b''
        if at<s.P.ch[0][0]: raise Exception('head')
        for k,(uo,us,_,_) in enumerate(s.P.ch):
            if uo<at+n and at<uo+us: d=s.chunk(k); o+=d[max(0,at-uo):at+n-uo]
        assert len(o)==n,(at,n,len(o)); return o
if __name__=='__main__':
    import sys
    P=Pkg(sys.argv[1]); print(P.ver,hex(P.flags),P.N,P.X,P.I,P.p); print(P.h[P.p:P.p+44].hex(' ')); 
    print(P.h[P.h.index(b'HeaderData')-4:][:140].hex(' '))
    try:
        chunks(P)
        for x in P.sec: print(x)
        print(P.ch[:4],P.end)
        P.f.seek(P.ch[0][2]); b=P.f.read(64); print(b.hex(' '))
    except Exception as e: print('ERR',e)
