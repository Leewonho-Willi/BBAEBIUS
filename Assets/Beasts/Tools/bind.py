import numpy as np,sys
from skeleton import data_for
def transition(x,a,b):
 t=np.clip((x-a)/(b-a),0.,1.)
 return t*t*(3-2*t)
def skin(kind):
 d=data_for(kind); spec=d['bones']
 file=np.load('cache/'+kind+'_mesh.npz')
 p=file['v']/d['scale'];x,y,z=p.T
 t=file['tri'];B=kind=='Bear'; ay=np.abs(y)
 names=list(spec)
 w=np.zeros((len(x),len(names)),dtype=np.float32)
 def blend(name,amt): w[:,names.index(name)]+=amt
 def layer(line,gates,amt):
  for name,g in zip(line,gates):
   blend(name,amt*(1-g));amt=amt*g
  blend(line[-1],amt)
 arm=transition(z,98+ay*.37,43 if B else 50)*transition(x,6,35)*transition(ay+np.maximum(50-z,0),5,23 if B else 15)
 thigh=transition(z,110,45)*transition(-x,8,39)*transition(ay+np.maximum(57-z,0),2,18)
 if B:
  arm*=1-transition(x,62,81)*transition(z,43,65)
  thigh*=transition(-x,87,72)
  tail=0
 else:
  # Keep lower mane attached to breast and skull rather than binding it to a paw.
  arm*=1-transition(z,37,50)*(1-transition(x-.11*(z-48),84,65)*transition((ay-9)*1.8+54-z+27,0,20))
  tail=transition(-x,76,96)*transition(z,76,100)+transition(-x,101,111)*(1-transition(z,76,100))
  thigh*=1-tail
  layer(['tail_'+str(a+1) for a in range(6)],[transition(-x,a-9,a+9) for a in (94,109,119,129,142)],tail)
 for sign,sd in ((1,'_L'),(-1,'_R')):
  named=lambda r:[b+sd for b in r]
  limb=(y*sign>0).astype(float)
  layer(named(['frontpaw','hand','forearm','arm','scapula']),
    [transition(z-.29*((x-53) if B else (x-66)),5.5,14),transition(z,12,28),transition(z,41 if B else 48,73 if B else 77),transition(z,65,103)],arm*limb)
  layer(named(['backpaw','foot','shin','thigh']),
    [transition(z-.26*(x+(55 if B else 64 if sign==1 else 84)),5,14),transition(z,18 if B else 25,42 if B else 47),transition(z,46,80)],thigh*limb)
 torso=np.clip(1-arm-thigh-tail,0,1)
 headgate=transition(x+.18*(z-110),69,107) if B else transition(x+.36*(z-127),66,109)
 neckgate=transition(x+.10*(z-98),32,80) if B else transition(x+.18*(z-110),33,87)
 # Neck and head follow different arcs across the mane and chest.
 layer(['pelvis','spine','chest','neck'],[transition(x,-66,-10),transition(x,-16,42),neckgate],torso)
 h=torso*neckgate*headgate
 blend('neck',-h)
 if B:
  jaw=transition(x,97,120)*transition(z,96,90)*transition(ay,17,8)
  ear=transition(z,123,132)*transition(ay,13,21)*transition(x,101,94)*transition(x,70,83)
 else:
  jaw=transition(x,104,127)*transition(z,118,110)*transition(ay,16,8)
  ear=transition(z,149,159)*transition(ay,14,21)*transition(x,121,110)*transition(x,97,107)
 blend('head',h*(1-jaw-ear));blend('jaw',h*jaw)
 blend('ear_L',h*ear*(y>0));blend('ear_R',h*ear*(y<=0))
 # Relax over mesh adjacency only, across UV seams but never across separate legs.
 e=np.concatenate((t[:,[0,1]],t[:,[1,2]],t[:,[2,0]]));a,b=np.vstack((e,e[:,::-1])).T
 fac=(1/np.maximum(.85,np.linalg.norm(p[a]-p[b],axis=1))).astype('f')
 den=np.bincount(a,weights=fac,minlength=len(p))
 for _ in range(6):
  for j in range(1,w.shape[1]):
   total=np.bincount(a,weights=fac*w[b,j],minlength=len(p))
   w[:,j]=.55*w[:,j]+.45*total/np.maximum(den,.00001)
 ind=np.argsort(-w,axis=1)[:,:4];val=np.take_along_axis(w,ind,axis=1)
 val[val<.007]=0
 val/=np.maximum(val.sum(axis=1,keepdims=True),1e-9)
 assert np.allclose(val.sum(axis=1),1.,atol=.001)
 weights=np.zeros_like(w);np.put_along_axis(weights,ind,val,axis=1)
 print(kind,'weighted verts',len(p),{nm:int(np.sum(weights[:,i]>.01)) for i,nm in enumerate(names)})
 np.savez('cache/'+kind+'_weights.npz',weights=weights,names=names)
if __name__=='__main__':
 for k in ['Bear','Lion']:skin(k)
