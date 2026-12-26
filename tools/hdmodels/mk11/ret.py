import bpy,numpy as np,math
W=__import__('os').getcwd().replace(chr(92),'/')+'/'; bpy.ops.wm.read_factory_settings(use_empty=True); z=np.load(W+'out/pose.npz'); PIC=['SKIN']*4+['FACE','EYES','EYES','HAIR','HORNS']; mats=[]
for i,p in enumerate(PIC):
    m=bpy.data.materials.new(str(i)); m.use_nodes=True; N=m.node_tree; b=next(n for n in N.nodes if n.type=='BSDF_PRINCIPLED'); t=N.nodes.new('ShaderNodeTexImage'); t.image=bpy.data.images.load(W+f'out/{p}.tga'); N.links.new(t.outputs['Color'],b.inputs['Base Color']); b.inputs['Roughness'].default_value=[.75,.7,.3,.5,.5,.2,.4,.6,.35][i]; b.inputs['Metallic'].default_value=.9 if i==2 else 0
    if i==7: N.links.new(t.outputs['Alpha'],b.inputs['Alpha'])
    if p in('SKIN','FACE'):
        s=N.nodes.new('ShaderNodeTexImage'); s.image=bpy.data.images.load(W+f'out/{p}_sheet.tga'); s.image.colorspace_settings.name='Non-Color'; sp=N.nodes.new('ShaderNodeSeparateColor'); N.links.new(s.outputs['Color'],sp.inputs[0]); c=N.nodes.new('ShaderNodeCombineColor'); N.links.new(sp.outputs[0],c.inputs[0]); N.links.new(sp.outputs[1],c.inputs[1]); c.inputs[2].default_value=1; nm=N.nodes.new('ShaderNodeNormalMap'); N.links.new(c.outputs[0],nm.inputs['Color']); N.links.new(nm.outputs[0],b.inputs['Normal'])
    mats.append(m)
for q in range(5):
    V=z[f'V{q}']*.01; I=z[f'I{q}']; me=bpy.data.meshes.new('m'); me.from_pydata(np.stack([-V[:,1],-V[:,0],V[:,2]],1).tolist(),[],I.tolist()); u=me.uv_layers.new(); vi=np.empty(len(me.loops),int); me.loops.foreach_get('vertex_index',vi); w=z[f'U{q}'][vi]; u.data.foreach_set('uv',np.c_[w[:,0],1-w[:,1]].ravel())
    for m in mats: me.materials.append(m)
    me.polygons.foreach_set('material_index',z[f'M{q}'].astype(int)); me.polygons.foreach_set('use_smooth',[True]*len(me.polygons)); me.update(); bpy.context.collection.objects.link(bpy.data.objects.new('m',me))
S=bpy.context.scene; h=z['V1'].mean(0)*.01; c=bpy.data.cameras.new('c'); c.lens=85; o=bpy.data.objects.new('c',c); hx,hy,hz=-h[1],-h[0],h[2]; S.collection.objects.link(o); S.camera=o
import mathutils
def aim(o,p,t): o.location=p; o.rotation_euler=(mathutils.Vector(t)-mathutils.Vector(p)).to_track_quat('-Z','Y').to_euler()
def light(e,p,col,s):
    l=bpy.data.lights.new('l','AREA'); l.energy=e; l.size=s; l.color=col; q=bpy.data.objects.new('l',l); S.collection.objects.link(q); aim(q,(hx+p[0],hy+p[1],hz+p[2]),(hx,hy,hz-.2))
light(75,(-1.2,-1.8,1.1),(1,.95,.88),.8); light(18,(1.8,-1.6,.1),(.8,.88,1),1.5); light(90,(1.5,1.5,1.0),(1,.75,.6),.6); light(60,(-1.6,1.4,.8),(.8,.85,1),.6)
try: S.render.engine='CYCLES'; S.cycles.samples=64; S.cycles.use_denoising=True
except Exception as e: print(e)
S.render.film_transparent=True; S.view_settings.view_transform='Standard'; S.render.resolution_x=S.render.resolution_y=640; S.cycles.samples=48; c.lens=122
a=math.radians(-33); t=(hx+.0,hy,hz-.115); aim(o,(t[0]+3*math.sin(a),t[1]-3*math.cos(a),t[2]+.05),t)
for k in range(1,7):
    if k>1:
        g=bpy.data.images.load(W+f'out/SKIN_C{k}.png')
        for m in mats[:4]: next(n for n in m.node_tree.nodes if n.type=='TEX_IMAGE' and 'sheet' not in n.image.name).image=g
    S.render.filepath=W+f'out/ret_C{k}.png'; bpy.ops.render.render(write_still=True)
