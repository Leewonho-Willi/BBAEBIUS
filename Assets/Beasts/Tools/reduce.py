import sys,os
from pathlib import Path
import numpy as np
import bpy
from mathutils import Vector
here=Path(__file__).resolve().parent
os.chdir(here)
sys.path.insert(0,str(here))
from skeleton import data_for
def reduce(k):
 bpy.ops.wm.read_factory_settings(use_empty=True)
 scene=bpy.context.scene
 scene.unit_settings.system='METRIC'
 scene.unit_settings.scale_length=.01
 source=np.load('cache/'+k+'_source.npz')
 m=bpy.data.meshes.new(k)
 v=source['v'];f=source['tri'];uv=source['uv']
 m.vertices.add(len(v));m.vertices.foreach_set('co',v.ravel())
 m.loops.add(f.size);m.loops.foreach_set('vertex_index',f.ravel())
 m.polygons.add(len(f));m.polygons.foreach_set('loop_start',np.arange(0,f.size,3,dtype=np.int32))
 m.update(calc_edges=True)
 print('source',k,len(m.vertices),len(m.polygons),flush=True)
 if m.validate(verbose=False):print("MESH VALIDATED",flush=True)
 assert len(m.loops)==len(uv)
 m.uv_layers.new(name='UVMap',do_init=False).uv.foreach_set('vector',uv.ravel())
 ob=bpy.data.objects.new(k,m)
 scene.collection.objects.link(ob);bpy.context.view_layer.objects.active=ob;ob.select_set(True)
 bpy.ops.object.mode_set(mode='EDIT')
 bpy.ops.mesh.select_all(action='SELECT')
 bpy.ops.mesh.normals_make_consistent(inside=False)
 bpy.ops.object.mode_set(mode='OBJECT')
 protect=ob.vertex_groups.new(name='Preserve')
 raw=np.empty(len(m.vertices)*3,dtype='f')
 m.vertices.foreach_get('co',raw); y,x,z=raw.reshape(-1,3).T
 mask=((-x>(99 if k=='Bear' else 93)) & (z>78))|(z<13)
 protect.add(np.where(mask)[0].tolist(),1.,'REPLACE')
 mod=ob.modifiers.new('Arena budget','DECIMATE');mod.ratio=.106 if k=='Bear' else .102
 mod.use_collapse_triangulate=True
 mod.ratio=.125 if k=='Bear' else .115
 bpy.ops.object.modifier_apply(modifier=mod.name)
 ob.vertex_groups.clear()
 bpy.ops.object.shade_smooth()
 m=ob.data
 print('REDUCED',k,len(m.vertices),len(m.polygons),flush=True)
 v=np.empty(len(m.vertices)*3,dtype='f');m.vertices.foreach_get('co',v)
 f=np.empty(len(m.loops),dtype=np.int32);m.loops.foreach_get('vertex_index',f)
 np.savez('cache/'+k+'_mesh.npz',v=v.reshape(-1,3)[:,[1,0,2]]*[-1.,1.,1.],tri=f.reshape(-1,3))
 mat=bpy.data.materials.new(k+'Coat');mat.use_nodes=True
 m.materials.append(mat)
 nodes=mat.node_tree.nodes;link=mat.node_tree.links.new
 bs=nodes.get('Principled BSDF')
 bs.inputs['Roughness'].default_value=.74
 bs.inputs['Specular IOR Level'].default_value=.24
 bs.inputs['Sheen Weight'].default_value=.09
 bs.inputs['Sheen Tint'].default_value=(.48,.31,.15,1)
 Path('Export').mkdir(exist_ok=True)
 for i,lbl in enumerate(['BaseColor','Normal','ORM']):
  fname=k+'_'+lbl
  img=bpy.data.images.load(str(here/'cache'/(fname+'.jpg')))
  if i:img.colorspace_settings.name='Non-Color'
  assert img.size[0]==4096;img.pixels[0]
  img.filepath_raw=str(here/'Export'/(fname+'.png'));img.file_format='PNG';img.save()
  if i==2:continue
  node=nodes.new("ShaderNodeTexImage");node.image=img
  node.location=(-710,310-i*370)
  if not i:link(node.outputs['Color'],bs.inputs['Base Color'])
  else:
   mp=nodes.new("ShaderNodeNormalMap");mp.location=(-345,-85);mp.inputs['Strength'].default_value=.63
   link(node.outputs['Color'],mp.inputs['Color']);link(mp.outputs['Normal'],bs.inputs['Normal'])
 bpy.ops.wm.save_as_mainfile(filepath=str(here/'cache'/(k+'_base.blend')))
for k in sys.argv[sys.argv.index('--')+1:]:reduce(k)
