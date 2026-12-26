"""before, now and the game's own, in the poses that were wrong: blender -b -P antes.py -- <mods folder> <out.png>"""
import bpy, sys, json, os, math, numpy as np
H=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,H); from hdrig import Rig
G,out=sys.argv[sys.argv.index('--')+1:]
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene
WHO=[('SUBZERO','sz-out',['SZSTANCE','SZDUCK','SZUPPERCUT']),('KABAL','kb-out',['TRSTANCE','TRDUCKPUNCH','TRHIPUNCH']),('NIGHTWOLF','nw-out',['INSTANCE','INDUCKPUNCH','INHIPUNCH']),('SHAOKAHN','sk-out',['BGSTANCE','BGWALK','BGPUNCH'])]
CW,CH=165,275; gi=bpy.data.images.new('gris',4,4); gi.generated_color=(.35,.5,.8,1)
def mat(im,n):
    m=bpy.data.materials.new(n); m.use_nodes=True; t=m.node_tree.nodes.new('ShaderNodeTexImage'); t.image=im; m.node_tree.nodes.active=t; return m
grey=mat(gi,'juego')
def put(v,t,at,ms,slot=None,uv=None):
    me=bpy.data.meshes.new('m'); me.from_pydata(np.stack([v[:,0]+at[0],-v[:,2],v[:,1]+at[1]],1).tolist(),[],t.tolist())
    for m in ms: me.materials.append(m)
    if uv is not None: me.polygons.foreach_set('material_index',slot); me.uv_layers.new().data.foreach_set('uv',np.stack([uv[:,0],1-uv[:,1]],1).astype('f').ravel())
    me.polygons.foreach_set('use_smooth',[True]*len(t)); o=bpy.data.objects.new('m',me); sc.collection.objects.link(o)
def text(s,x,y,z=17):
    t=bpy.data.curves.new('t','FONT'); t.body=s; t.size=z; t.align_x='CENTER'; o=bpy.data.objects.new('t',t); o.rotation_euler=(math.pi/2,0,0); o.location=(x,-500,y); sc.collection.objects.link(o)
for row,(id,new,cl) in enumerate(WHO):
    for side,(js,mod) in enumerate([(id+'-inst.json',G+'/HD '+id),(id+'.json',os.path.join(H,'..',new,'HD '+id))]):
        J=json.load(open(os.path.join(H,js))); r=Rig('%s/HD_%s.skin.hdrig'%(mod,id)); tri=np.array(J['tri']).reshape(-1,3); uv=np.array(J['uv']).reshape(-1,2); slot=np.zeros(len(tri),int); ms=[]
        for k,l in enumerate(J['mats']): ms.append(mat(bpy.data.images.load(os.path.abspath(G+'/HD '+id+'/'+l[4]),check_existing=True),l[4])); slot[int(l[1]):int(l[1])+int(l[2])]=k
        for i,n in enumerate(cl):
            c=next(c for c in J['clips'] if c['name']==n); f=c['frames'][-1 if 'PUNCH' in n else 1]; own=np.array(f['own']).reshape(-1,3); mx=(own[:,0].min()+own[:,0].max())/2; at=((i*3.35+side)*CW,-row*CH); own_stand=n.endswith('STANCE') or n.endswith('WALK')
            if own_stand and not (id=='SHAOKAHN' and side==1) and id=='SHAOKAHN':       # what he showed standing: his own clip
                w=r.world(next(c for c in r.clips if c['kind']==(0 if n.endswith('STANCE') else 2)),0); v=r.skin(*w)
            else: h=np.array(f['hd']).reshape(-1,12); v=r.skin(h[:,:9].reshape(-1,3,3),h[:,9:])
            put(v-[mx,0,0],tri,at,ms,slot,uv); text('ANTES' if side==0 else 'AHORA',at[0],at[1]-24)
            if side: put(own-[mx,0,0],np.array(J['ownTri']).reshape(-1,3),(at[0]+CW,at[1]),[grey]); text('ORIGINAL',at[0]+CW,at[1]-24)
wd,ht=CW*9.7,CH*4; cam=bpy.data.objects.new('cam',bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera=cam; cam.data.type='ORTHO'; cam.data.clip_end=9000; cam.data.ortho_scale=max(wd,ht); cam.rotation_euler=(math.pi/2,0,0); cam.location=(CW*4.35,-3000,CH-ht/2-35)
sc.render.engine='BLENDER_WORKBENCH'; sh=sc.display.shading; sh.light='STUDIO'; sh.color_type='TEXTURE'; sh.background_type='VIEWPORT'; sh.background_color=(.12,.12,.14); sc.display.render_aa='8'; sc.view_settings.view_transform='Standard'; sc.render.resolution_x=2400; sc.render.resolution_y=int(2400*ht/wd); sc.render.filepath=out; bpy.ops.render.render(write_still=True)
