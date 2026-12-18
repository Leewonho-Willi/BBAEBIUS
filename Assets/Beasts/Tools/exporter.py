import bpy, os, numpy as np, sys,json
from pathlib import Path
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here));os.chdir(here)
from studio import open_stage
import motion
from skeleton import data_for
def export(k):
 scene,o=open_stage(k)
 d=data_for(k)
 rig=motion.create_rig(d)
 rig.name='Armature'
 w=np.load(here/'cache'/(k+'_weights.npz')); assert len(o.data.vertices)==len(w['weights'])
 for n,col in zip(w['names'],w['weights'].T):
  g=o.vertex_groups.new(name=str(n))
  for i in np.flatnonzero(col):g.add([int(i)],float(col[i]),'REPLACE')
 o.parent=rig
 mod=o.modifiers.new('Skin','ARMATURE');mod.object=rig
 rig.select_set(True);o.select_set(True)
 base=here/'Export'
 def fbx(name,anim):
  bpy.ops.export_scene.fbx(filepath=str(base/(name+'.fbx')), use_selection=True, object_types={'ARMATURE'} if anim else {'ARMATURE','MESH'}, apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',use_space_transform=True,bake_space_transform=False,add_leaf_bones=False,use_armature_deform_only=True,bake_anim=anim,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0.,path_mode='STRIP',mesh_smooth_type='FACE')
 fbx(k,False)
 o.select_set(False)
 meta={'species':k,'joints':len(rig.data.bones),'triangles':len(o.data.polygons),'actions':{}}
 for seq in ['Idle','Attack','Walk']:
  action=motion.make_action(rig,d,seq)
  meta['actions'][seq]=motion.clip_info(d,seq)
  fbx(k+'_'+seq,True)
 print('BUILT',k,meta,flush=True)
 (base/(k+'.json')).write_text(json.dumps(meta,indent=2))
 rig.show_in_front=False;rig.hide_render=True
 rig.select_set(False);o.select_set(True);bpy.context.view_layer.objects.active=o
 scene.frame_set(1)
 for area in (bpy.context.screen.areas if bpy.context.screen else []):
  if area.type=='VIEW_3D':
   sp=area.spaces.active;sp.clip_end=10000;sp.region_3d.view_location=(0,0,70);sp.region_3d.view_distance=390
   sp.shading.color_type='TEXTURE'
 for pic in bpy.data.images:
  if pic.source=='FILE' and pic.filepath:pic.pack()
 bpy.ops.wm.save_as_mainfile(filepath=str(here/'cache'/(k+'.blend')),compress=True)
for k in sys.argv[sys.argv.index('--')+1:]:export(k)
