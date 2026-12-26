import sys,collections,re
from tab import *
def load(name):
    T=Tables(name); n=T.names; T.imp=[]
    for k in range(T.P.I[0]): a=struct.unpack_from('<5i',T.impraw,k*20); T.imp.append((a[0],n[a[1]]+(f'_{a[2]-1}' if a[2] else '')))
    T.ex=[]
    for k in range(T.P.X[0]):
        a=struct.unpack_from('<19i',T.exraw,k*76); c=a[0]
        T.ex.append([c,a[1],n[a[2]]+(f'_{a[3]-1}' if a[3] else ''),a[13],a[14]+(a[15]<<32),a])
    def nm(i): return T.imp[-i-1][1] if i<0 else T.ex[i-1][2] if i else ''
    def path(i):
        o=[]
        while i>0: o.append(T.ex[i-1][2]); i=T.ex[i-1][1]
        return '/'.join(reversed(o))
    T.cls=lambda k:nm(T.ex[k][0]); T.path=lambda k:path(k+1); T.nm=nm
    return T
if __name__=='__main__':
    T=load(sys.argv[1]); C=collections.Counter(T.cls(k) for k in range(len(T.ex))); print(C.most_common(30))
    r=re.compile(sys.argv[2],re.I)
    for k in range(len(T.ex)):
        if r.search(T.cls(k)+' '+T.path(k)): print(k,T.cls(k),T.path(k),T.ex[k][3])
