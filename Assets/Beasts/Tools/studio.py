from pathlib import Path
import sys,os,math,bpy
from mathutils import Vector
here=Path(__file__).resolve().parent
os.chdir(here)
sys.path.insert(0,str(here))
def open_stage(k,suffix='_base'):
 bpy.ops.wm.open_mainfile(filepath=str(here/'cache'/(k+suffix+'.blend')))
 return bpy.context.scene,bpy.data.objects[k]
def point(obj,p):
 obj.rotation_euler=(Vector(p)-obj.location).to_track_quat('-Z','Y').to_euler()
def camera(scene,eye=(527,-433,155),focus=(0,0,73),lens=72):
 bpy.ops.object.camera_add(location=eye)
 cam=bpy.context.object
 cam.data.lens=lens;cam.data.clip_end=10000;cam.data.clip_start=1
 point(cam,focus)
 scene.camera=cam
 return cam
def studio(scene,k):
 world=bpy.data.worlds.new('Umber');scene.world=world;world.use_nodes=True;world.node_tree.nodes['Background'].inputs['Color'].default_value=(.16,.178,.23,1)
 for pos,strength,r,c in [((295,-322,408),2900000,230,(1,.89,.77)),((-260,160,318),4100000,185,(1,.73,.45)),((-210,-272,189),960000,195,(.68,.78,1.))]:
  bpy.ops.object.light_add(type='AREA',location=pos);o=bpy.context.object;o.data.shape='DISK';o.data.energy=strength;o.data.size=r;o.data.color=c;point(o,(0,0,80))
 bpy.ops.mesh.primitive_plane_add(size=9500,location=(0,0,-.35))
 mat=bpy.data.materials.new('Velvet');mat.diffuse_color=(.07,.06,.05,1);bpy.context.object.data.materials.append(mat)
 return camera(scene)
def setup(scene,w,h,samples=4):
 scene.render.engine='CYCLES'
 scene.cycles.samples=samples;scene.cycles.use_denoising=True;scene.cycles.max_bounces=3;scene.cycles.use_adaptive_sampling=True
 scene.render.resolution_x=w;scene.render.resolution_y=h;scene.render.resolution_percentage=100
 scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGB'
 try:
  pref=bpy.context.preferences.addons['cycles'].preferences;pref.compute_device_type='OPTIX';pref.get_devices()
  enabled=False
  for d in pref.devices:
   d.use=d.type=='OPTIX';enabled=enabled or d.use
  if enabled:scene.cycles.device='GPU'
 except Exception as err:print('CPU:',err)
 scene.view_settings.view_transform='AgX'
 scene.view_settings.look='AgX - Medium High Contrast'
def snap(scene,target):
 scene.render.filepath=str(here/target)
 bpy.ops.render.render(write_still=True)
if __name__=='__main__':
 for k in sys.argv[sys.argv.index('--')+1:]:
  sc,o=open_stage(k);cam=studio(sc,k);setup(sc,1000,640);snap(sc,k+'_test.png')
