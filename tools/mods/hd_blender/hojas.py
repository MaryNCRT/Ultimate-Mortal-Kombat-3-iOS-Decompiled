"""every move, HD beside the game's own: blender -b -P hojas.py -- <json> <mod folder> <out prefix>"""
import bpy, sys, json, os, math, numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from hdrig import Rig
js,mod,out=sys.argv[sys.argv.index('--')+1:]; J=json.load(open(js)); r=Rig(os.path.join(mod,'HD_%s.skin.hdrig'%J['id']))
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene
mats=[]; slot=np.zeros(len(J['tri'])//3,int)
for k,l in enumerate(J['mats']):
    m=bpy.data.materials.new(l[4]); m.use_nodes=True; nt=m.node_tree; t=nt.nodes.new('ShaderNodeTexImage'); t.image=bpy.data.images.load(os.path.join(mod,l[4]),check_existing=True); nt.nodes.active=t; nt.links.new(t.outputs[0],next(n for n in nt.nodes if n.type=='BSDF_PRINCIPLED').inputs['Base Color']); mats.append(m); slot[int(l[1]):int(l[1])+int(l[2])]=k
grey=bpy.data.materials.new('juego'); grey.diffuse_color=(.35,.5,.8,1); gi=bpy.data.images.new('gris',4,4); gi.generated_color=(.35,.5,.8,1); grey.use_nodes=True; gt=grey.node_tree.nodes.new('ShaderNodeTexImage'); gt.image=gi; grey.node_tree.nodes.active=gt
tri=np.array(J['tri']).reshape(-1,3); uv=np.array(J['uv']).reshape(-1,2); own=np.array(J['ownTri']).reshape(-1,3)
def put(v,t,at,own_):
    me=bpy.data.meshes.new('m'); v=np.stack([v[:,0]+at[0],-v[:,2],v[:,1]+at[1]],1); me.from_pydata(v.tolist(),[],t.tolist())
    if own_: me.materials.append(grey)
    else:
        for m in mats: me.materials.append(m)
        me.polygons.foreach_set('material_index',slot); me.uv_layers.new().data.foreach_set('uv',np.stack([uv[:,0],1-uv[:,1]],1).astype('f').ravel())
    me.polygons.foreach_set('use_smooth',[True]*len(t)); o=bpy.data.objects.new('m',me); sc.collection.objects.link(o)
CW,CH,PER=300,250,10
cam=bpy.data.objects.new('cam',bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera=cam; cam.data.type='ORTHO'; cam.data.clip_end=9000
sc.render.engine='BLENDER_WORKBENCH'; sh=sc.display.shading; sh.light='STUDIO'; sh.color_type='TEXTURE'; sc.display.render_aa='FXAA'; sc.view_settings.view_transform='Standard'
sc.world=bpy.data.worlds.new('w'); sh.background_type='VIEWPORT'; sh.background_color=(.12,.12,.14)
C=J['clips']
for pg in range(0,len(C),PER):
    for o in [o for o in sc.objects if o!=cam]: me=o.data; bpy.data.objects.remove(o); (bpy.data.meshes if isinstance(me,bpy.types.Mesh) else bpy.data.curves).remove(me)
    part=C[pg:pg+PER]
    for y,c in enumerate(part):
        col,row=y%2,y//2
        for x,f in enumerate(c['frames']):
            h=np.array(f['hd']).reshape(-1,12); at=((col*8+x*2)*CW,-row*CH*1.15)
            H=np.array(f['own']).reshape(-1,3); mx=(H[:,0].min()+H[:,0].max())/2
            put(r.skin(h[:,:9].reshape(-1,3,3),h[:,9:])-[mx,0,0],tri,at,False); put(H-[mx,0,0],own,(at[0]+CW,at[1]),True)
        t=bpy.data.curves.new('t','FONT'); t.body=c['name']+'  '+' '.join(str(f['k']) for f in c['frames']); t.size=26; o=bpy.data.objects.new('t',t); o.rotation_euler=(math.pi/2,0,0); o.location=(col*8*CW-120,-400,-row*CH*1.15-28); sc.collection.objects.link(o)
    rows=math.ceil(len(part)/2); wd,ht=16*CW,rows*CH*1.15
    cam.data.ortho_scale=max(wd,ht); cam.rotation_euler=(math.pi/2,0,0); cam.location=(wd/2-CW/2,-3000,-ht+CH*1.15+ht/2-40); sc.render.resolution_x=2400; sc.render.resolution_y=int(2400*ht/wd); sc.render.filepath='%s_%d.png'%(out,pg//PER); bpy.ops.render.render(write_still=True)
