from geom import *
def normalize(kind):
 p,n,uv,f,tex=geo(kind)
 if kind=='Lion':
  pos=p[p[:,2]<8,:2]
  delta=pos[pos[:,0]>0].mean(0)-pos[pos[:,0]<0].mean(0)
  a=np.arctan2(delta[1],delta[0]); print('angle',np.rad2deg(a))
  rot=np.array([[np.cos(a),-np.sin(a)],[np.sin(a),np.cos(a)]])
  p[:,:2]=p[:,:2]@rot;n[:,:2]=n[:,:2]@rot
 p[:,0]-=sum(p[(p[:,2]<10)&(p[:,0]*side>0),0].mean() for side in [1,-1])*.5 - 4
 p[:,1]-=p[p[:,2]<8,1].mean()
 return p,n,uv,f,tex
if __name__=='__main__':
 for kind in ('Bear','Lion'):
  p,n,_,_,_=normalize(kind)
  print(kind,np.min(p,0),np.max(p,0))
  for z in (4,13,25,38,49,60,73,96):
   print(z, ([(q.mean(0)[:2].round(0),q.min(0)[:2].round(0),q.max(0)[:2].round(0)) for x in (1,-1) for y in [1,-1] if len(q:=p[(abs(p[:,2]-z)<3)&(p[:,0]*x>0)&(p[:,1]*y>0)&(p[:,0]>-98)])]))
  for mode in 'zy':chart(kind,p,n,mode,'n')
