import numpy as np, json,struct
from pathlib import Path
def geo(kind):
 name='grizzly-bear' if kind=='Bear' else 'lion'
 buf=Path(name+'.glb').read_bytes()
 a=struct.unpack("<I",buf[12:16])[0]
 j=json.loads(buf[20:20+a])
 def view(i):
  v=j["bufferViews"][i];offset=v.get("byteOffset",0)+28+a
  return memoryview(buf)[offset:offset+v["byteLength"]]
 def raw(i,dt,n):
  item=j['accessors'][i]
  step=j['bufferViews'][item['bufferView']].get('byteStride',4*n)
  return np.ndarray((item['count'],n),dtype=dt,buffer=view(item['bufferView']),offset=item.get('byteOffset',0),strides=(step,4))
 p=j['meshes'][0]['primitives'][0];attrs=p['attributes']
 pos=raw(attrs['POSITION'],'f4',3)[:,[2,0,1]]*np.array([100.,-100.,100.])
 norm=raw(attrs['NORMAL'],'f4',3)[:,[2,0,1]]*np.array([1.,-1.,1.])
 uv=raw(attrs['TEXCOORD_0'],'f4',2)
 tri=raw(p['indices'],'u4',1).reshape(-1,3)
 tex=[view(j['images'][x['source']]['bufferView']) for x in j["textures"]]
 return pos,norm,uv,tri,tex
def chart(kind,pos,norm,mode='z',prefix=''):
 import cv2
 dim={'z':(0,2,1),'y':(0,1,2),'x':(1,2,0)}[mode]
 i,j,k=dim
 out=np.full((630,940,3),39,np.uint8)
 u,v= (470+3*pos[:,i]).astype(int),(600-3*pos[:,j]-(300 if j==1 else 0)).astype(int)
 order=np.argsort(pos[:,k])
 lx=np.clip(norm[:,k]*.6+norm[:,2]*.32,.05,1)*140+72
 out[v[order],u[order],:]=lx[order,None]
 for coord in range(-150,151,10):
  x=470+3*coord;cv2.line(out,(x,0),(x,600),(58,56,43),1)
  if coord%20==0:cv2.putText(out,str(coord),(x-14,621),0,.42,(150,210,240),1,cv2.LINE_AA)
 for coord in range(-100 if j==1 else 0,101 if j==1 else 201,10):
  y=600-3*coord-(300 if j==1 else 0);cv2.line(out,(0,y),(939,y),(58,56,43),1)
  if coord%20==0:cv2.putText(out,str(coord),(2,y-2),0,.42,(150,220,250),1,cv2.LINE_AA)
 cv2.imwrite(prefix+kind+mode+'.png',out)
if __name__=='__main__':
 for kind in ['Bear','Lion']:
  pos,norm,*_=geo(kind)
  for mode in 'zy':chart(kind,pos,norm,mode)
