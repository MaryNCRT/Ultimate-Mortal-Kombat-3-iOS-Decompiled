# blender -b -P menos.py : each piece thinned, its weights and pictures' places kept
import bpy,numpy as np
W=__import__('os').getcwd().replace(chr(92),'/')+'/out/'; z=np.load(W+'geo.npz'); out={k:z[k] for k in('names','P','L')}
KEEP=[.29,1,.5,1,.5]
for q in range(5):
    V,I,U,B,G,M=[z[f'{a}{q}'] for a in 'VIUBWM']
    if KEEP[q]==1: 
        for a,x in zip('VIUBWM',(V,I,U,B,G,M)): out[a+str(q)]=x
        if q!=1: continue
        continue
    # points that are one place are one, so what is thinned stays closed; the pictures' places go with the corners
    key,first,inv=np.unique(np.round(V,3),axis=0,return_index=True,return_inverse=True); inv=inv.ravel(); T=inv[I]; ok=(T[:,0]!=T[:,1])&(T[:,1]!=T[:,2])&(T[:,0]!=T[:,2]); T=T[ok]; m=M[ok]; C=I[ok]
    me=bpy.data.meshes.new('m'); me.from_pydata(V[first].tolist(),[],T.tolist()); 
    n=len(me.polygons); assert n==len(T); u=me.uv_layers.new(); lv=C.ravel(); u.data.foreach_set('uv',U[lv].ravel().astype(float)); 
    for i in range(int(M.max())+1): me.materials.append(bpy.data.materials.new(str(i)))
    me.polygons.foreach_set('material_index',m.astype(int)); o=bpy.data.objects.new('m',me); bpy.context.collection.objects.link(o)
    for b in np.unique(B[G>0]): o.vertex_groups.new(name=str(b))
    for v,f in enumerate(first):
        for b,w in zip(B[f],G[f]):
            if w>0: o.vertex_groups[str(b)].add([v],float(w),'ADD')
    d=o.modifiers.new('d','DECIMATE'); d.ratio=KEEP[q]; d.use_collapse_triangulate=True
    e=o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); e.calc_loop_triangles(); L=e.loop_triangles
    lp=np.array([t.loops[:] for t in L]); mi=np.array([t.material_index for t in L]); lv=np.array([l.vertex_index for l in e.loops]); uv=np.array([x.uv[:] for x in e.uv_layers[0].data]); P=np.array([v.co[:] for v in e.vertices]); gn=[int(g.name) for g in o.vertex_groups]
    b=np.zeros((len(P),4),int); w=np.zeros((len(P),4))
    for i,v in enumerate(e.vertices):
        for j,(x,g) in enumerate(sorted(((g.weight,gn[g.group]) for g in v.groups),reverse=True)[:4]): w[i,j]=x; b[i,j]=g
    w/=np.maximum(w.sum(1,keepdims=True),1e-6)
    # corners back to points with a picture's place each
    k=np.c_[lv[lp.ravel()],np.round(uv[lp.ravel()],5)]; un,ix,iv=np.unique(k,axis=0,return_index=True,return_inverse=True); s=lv[lp.ravel()][ix]
    out.update({f'V{q}':P[s],f'I{q}':iv.reshape(-1,3),f'U{q}':uv[lp.ravel()][ix],f'B{q}':b[s],f'W{q}':w[s],f'M{q}':mi}); print('PIEZA',q,len(V),'->',len(s),'triangulos',len(I),'->',len(mi))
np.savez(W+'geo2.npz',**out)
