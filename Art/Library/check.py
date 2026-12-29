import numpy as np, json
from pathlib import Path
def mat(q):
 x,y,z,w=q/np.linalg.norm(q)
 return np.array([1-2*y*y-2*z*z,2*x*y-2*z*w,2*x*z+2*y*w,2*x*y+2*z*w,1-2*x*x-2*z*z,2*y*z-2*x*w,2*x*z-2*y*w,2*y*z+2*x*w,1-2*x*x-2*y*y]).reshape(3,3)
def pose(g,t):
 n=g['nodes'];p=np.zeros((len(n),3));r=np.zeros((len(n),3,3))
 u={};parent={j:i for i,v in enumerate(n) for j in v.get('children',[])}
 if t>=0:
  for i,what,times,tr in g['tracks']:
   a=max(0,min(len(times)-2,np.searchsorted(times,t)-1))
   b=min(a+1,len(times)-1);v=np.clip((t-times[a])/(times[b]-times[a]),0,1) if b>a else 0
   start,end=np.array(tr[a]),np.array(tr[b])
   if what=='rotation' and start@end<0:end=-end
   u[i,what]=start*(1-v)+end*v
 for i in reversed(range(len(n))):
  j=parent.get(i)
  pp=p[j] if j!=None else np.zeros(3)
  rp=r[j] if j!=None else np.array([[1,0,0],[0,0,-1],[0,1,0]])
  p[i]=pp+rp@u.get((i,'translation'),n[i].get('translation',[0,0,0]))
  r[i]=rp@mat(u.get((i,'rotation'),n[i].get('rotation',[0,0,0,1])))
 return p*100,r
if __name__=='__main__':
 for f in sorted(Path(__file__).parent.glob('*.json')):
  g=json.loads(f.read_text());end=max(t[-1] for i,w,t,v in g['tracks'])
  p0,r0=pose(g,-1)
  if f.stem=='Sword_Idle':
   print('bind',[(i,p0[i].round(1).tolist()) for i in [0,19,38,37,36,23,26,29,35,44,47,48,50,51]])
   print('hand',r0[36].round(2))
  times=np.linspace(0,end,13); frames=[pose(g,t) for t in times]
  p,r=map(np.array,zip(*frames))
  if f.stem.startswith(('Idle','Hit_','Jog','Sprint','Sword_Idle')):
   print(f.stem,'START',p[0,[36,38,44,48,51]].round().astype(int).tolist(),'END',p[-1,[36,38,44,48,51]].round().astype(int).tolist())
  if f.stem=='Sword_Idle':print('idle hand',r[0,36].round(2),'hand world change',(r[0,36]@r0[36].T).round(2))
  print(f.stem,'hips',p[:,51,1].round().astype(int),'wrist speed',np.linalg.norm(np.diff(p[:,36]-p[:,51],axis=0),axis=1).round().astype(int))
