from geom import *
from dims import normalize
from skeleton import data_for
for k in ['Bear','Lion']:
 p,n,uv,t,tex=normalize(k)
 r=Path("cache")
 r.mkdir(exist_ok=True)
 for a,label in zip(tex,['BaseColor','Normal','ORM']):
  (r/(k+'_'+label+'.jpg')).write_bytes(a)
 if k=='Bear':
  # Taper the conspicuously long original brush into a short brown bear tail.
  x,y,z=p.T
  select=(x<-75)&(z>50)&(z<112)&(abs(y)<13)
  sh=np.clip((-x-77)/14,0,1)*np.clip((110-z)/24,0,1)*np.clip((14-abs(y))/5,0,1)
  p[:,2]=z+sh*(105-z)*.53
  p[:,0]=x+sh*(-x-78)*.34
 p=p*data_for(k)['scale']
 p[:,2]-=p[:,2].min()
 # Weld spatially coincident UV boundaries; preserve texture splits on loops.
 points,ind,rev=np.unique(np.round(p,3),axis=0,return_index=True,return_inverse=True)
 rev=rev.reshape(-1)
 v=p[ind][:,[1,0,2]]*np.array([1.,-1.,1.])
 t=t[:,::-1]
 t0=rev[t]
 good=(t0[:,0]!=t0[:,1])&(t0[:,1]!=t0[:,2])&(t0[:,2]!=t0[:,0])
 texcoords=uv[t[good]].reshape(-1,2).copy()
 texcoords[:,1]=1-texcoords[:,1]
 np.savez(r/(k+'_source.npz'),v=v.astype('f'),tri=t0[good].astype('i'),uv=texcoords.astype('f'))
 print(k,v.shape,t0[good].shape)
