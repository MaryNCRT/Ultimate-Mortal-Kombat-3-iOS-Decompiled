import numpy as np
from hdrig import q2m
def m2q(m):
    K=np.array([[m[0,0]-m[1,1]-m[2,2],0,0,0],[m[0,1]+m[1,0],m[1,1]-m[0,0]-m[2,2],0,0],[m[0,2]+m[2,0],m[1,2]+m[2,1],m[2,2]-m[0,0]-m[1,1],0],[m[1,2]-m[2,1],m[2,0]-m[0,2],m[0,1]-m[1,0],np.trace(m)]]); w,v=np.linalg.eigh(K+np.tril(K,-1).T); q=v[:,-1]; assert np.abs(q2m(q)-m).max()<1e-3,np.abs(q2m(q)-m).max(); return q
