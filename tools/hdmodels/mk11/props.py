from ls import *
def props(T,b,p=0):
    n=T.names; o={}
    while p+8<=len(b):
        i,m=struct.unpack_from('<ii',b,p)
        if n[i]=='None': return o,p+8
        t,_,sz,ai=struct.unpack_from('<iiii',b,p+8); t=n[t]; q=p+24; ex=None
        if t in('StructProperty','ByteProperty'): ex=n[struct.unpack_from('<i',b,q)[0]]; q+=8
        if t=='BoolProperty': v=b[q]; q+=4; sz=0
        else: v=b[q:q+sz]
        o[n[i]+(f'[{ai}]' if ai else '')]=(t,ex,v); p=q+sz
    return o,p
def raw(T,k): e=T.ex[k]; return T.D.get(e[4],e[3])
