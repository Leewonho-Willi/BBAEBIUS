from pathlib import Path
import sys,bpy,math
sys.path.insert(0,str(Path(__file__).resolve().parent))
from studio import *
sc,bear=open_stage('Bear','')
rig=bear.parent
with bpy.data.libraries.load(str(here/'cache/Lion.blend'),link=False) as (src,dst):
 dst.objects=src.objects
for ob in dst.objects:
 if ob:bpy.context.scene.collection.objects.link(ob)
lion=bpy.data.objects['Lion']
for ob,x,y,yaw in [(bear,-148,-8,41),(lion,142,11,-43)]:
 r=ob.parent;r.location=(x,y,0);r.rotation_euler.z=math.radians(yaw)
sc.frame_set(12)
cam=studio(sc,'Bear')
cam.location=(0,-925,137);point(cam,(0,-10,78));cam.data.lens=56
for ob in sc.objects:
 if ob.type=='LIGHT':ob.data.energy*=.56
 if ob.type=='MESH' and ob not in [bear,lion]:
  m=ob.data.materials[0];m.use_nodes=True
  b=m.node_tree.nodes.get('Principled BSDF');b.inputs['Roughness'].default_value=.85
  n=m.node_tree.nodes.new('ShaderNodeTexNoise');n.inputs['Scale'].default_value=390
  ramp=m.node_tree.nodes.new('ShaderNodeValToRGB')
  ramp.color_ramp.elements[0].color=(.043,.028,.014,1);ramp.color_ramp.elements[1].color=(.24,.157,.096,1)
  m.node_tree.links.new(n.outputs['Fac'],ramp.inputs[0]);m.node_tree.links.new(ramp.outputs[0],b.inputs['Base Color'])
  bump=m.node_tree.nodes.new('ShaderNodeBump');bump.inputs['Distance'].default_value=1.7
  m.node_tree.links.new(n.outputs['Fac'],bump.inputs['Height']);m.node_tree.links.new(bump.outputs[0],b.inputs['Normal'])
sc.world.node_tree.nodes['Background'].inputs['Color'].default_value=(.042,.046,.061,1)
setup(sc,1600,720,10)
snap(sc,'Beasts.png')
