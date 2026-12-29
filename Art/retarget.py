"""Quaternius GLB world rotations and foot targets, sampled on the AzureArc time line.
Run Dev/MotionTools/unpack.cjs after updating the source clips."""
from mathutils import Vector as V,Quaternion as Q,Matrix,Euler
from math import radians,pi,sin,sqrt
from pathlib import Path
from bisect import bisect_right
import json
def rot(x=0,y=0,z=0):return Euler(tuple(map(radians,(x,y,z))),'XYZ').to_quaternion()
# Progress to original frames (30 Hz), synchronised to the active windows in ArcGame.
sequences={
 0:('Idle_Loop',[(0,0),(1,75)]),
 1:('Sprint_Loop',[(0,0),(1,20)]),
 2:('Sword_Combo_A',[(0,0),(.24,4.6),(.45,7.65),(.69,11),(1,16)]),
 3:('Sword_Combo_B',[(0,0),(.28,6),(.46,8.1),(.66,11.2),(1,21)]),
 4:('Sword_Combo_C',[(0,0),(.24,6),(.41,15),(.58,19.8),(.72,23),(1,32)]),
 6:('Sword_Dash',[(0,0),(.21,5.2),(.32,8.5),(.45,10),(.60,12.2),(1,22)]),
 7:('Sword_Attack',[(0,0),(.28,10),(.46,13.6),(.67,17),(1,24)]),
 8:('Sword_Sweep',[(0,0),(.3,12.2),(.465,14),(.65,15.8),(1,23)]),
 9:('Sword_Slam',[(0,0),(.36,14),(.565,19.4),(.70,22),(1,35)]),
 17:('Hit_Chest',[(0,0),(1,10)]),
 13:('Sword_Block',[(0,0),(.19,4),(.66,14),(1,33)])
}
def clock(knots,t):
 for i,((a,f),(b,g)) in enumerate(zip(knots,knots[1:])):
  if t>b:continue
  x=(t-a)/(b-a)
  def rate(j):
   u,v=knots[max(0,j-1)];w,z=knots[j];y,h=knots[min(len(knots)-1,j+1)]
   if not j or j==len(knots)-1:return (h-v)/(y-u)
   return 2/((w-u)/(z-v)+(y-w)/(h-z))
  return (f+(g-f)*x*x*(3-2*x)+(b-a)*x*(1-x)*(rate(i)*(1-x)-rate(i+1)*x))/30
 return knots[-1][1]/30
def quat(v):return Q((v[3],*v[:3])).normalized()
class Take:
 def __init__(self,name):
  src=json.loads((Path(__file__).parent/'Library'/(name+'.json')).read_text())
  self.nodes=src['nodes']
  self.parent={j:i for i,node in enumerate(self.nodes) for j in node.get('children',[])}
  self.rest={i:(V(node.get('translation',[0,0,0]))*100,quat(node.get('rotation',[0,0,0,1]))) for i,node in enumerate(self.nodes)}
  self.curves=[]
  for i,key,times,values in src['tracks']:
   if key=='rotation':values=list(map(quat,values))
   elif key=='translation':values=[V(v)*100 for v in values]
   else:continue
   self.curves.append((i,key,times,values))
  self.bind,self.axes=self.calc(-1)
  assert self.nodes[36]['name']=='DEF-hand.R' and self.nodes[51]['name']=='DEF-hips'
 def calc(self,t):
  vals={}
  if t>=0:
   for i,key,times,values in self.curves:
    j=max(0,min(len(times)-1,bisect_right(times,t)-1));k=min(j+1,len(times)-1)
    v=0 if k==j else max(0,min(1,(t-times[j])/(times[k]-times[j])))
    vals[i,key]=values[j].slerp(values[k],v) if key=='rotation' else values[j].lerp(values[k],v)
  p={None:V()};r={None:rot(90)}
  for i in reversed(range(len(self.nodes))):
   j=self.parent.get(i);a,q=self.rest[i]
   p[i]=p[j]+r[j]@vals.get((i,'translation'),a)
   r[i]=r[j]@vals.get((i,'rotation'),q)
  return p,r
 def sample(self,t):
  p,q=self.calc(t)
  return p,{i:(q[i]@self.axes[i].inverted()).normalized() for i in self.rest}
cache={}
def sample(i,t):
 name,knots=sequences[i]
 if name not in cache:cache[name]=Take(name)
 return cache[name].sample(clock(knots,t))
def smooth(u):
 u=min(1,max(0,u));return u*u*(3-2*u)
def blend(i,t):
 if i in (0,1):return 1
 return 1-smooth((t-(.75 if i!=13 else .78))/(.25 if i!=13 else .22))
def target(i,t):
 p,r=sample(i,t if i<2 or i==17 else min(t,.75))
 # Both avatars use the same units and -Y forward. Preserve lateral and vertical
 # movement, leaving locomotion along the world path to the gameplay code.
 origin=V((0,8.6 if i in (0,17) else 6 if i==1 else 1,0))
 root=p[51]-origin
 root.x*=.91;root.y*=.9;root.z=94+(root.z-91.7)*.94
 G={'Hips':r[51],'Body':r[40],'Head':r[0]}
 ankles={}
 for s,a,l in [(-1,38,50),(1,19,46)]:
  ankle=p[l-2]-origin
  ankle.xy=ankle.xy*.937
  foot=r[l-2]
  zmin=min((foot@V((0,y,-9))).z for y in (-14,5))
  ankle.z=max(.25-zmin,9.2+max(0,p[l-2].z-10.6)*.93)
  ankles[s]=ankle
  G['Foot'+str(s)]=foot
  for name,idx in [('Arm',a),('Elbow',a-1)]:
   G[name+str(s)]=r[idx]@rot(0,-s*90)
  # Align upper/lower chains to the actual source joint positions, not bone rolls.
  for name,idx,v in [('Arm',a,V((-1 if s<0 else 1,0,-28))),('Elbow',a-1,V((0,0,-29)))]:
   key=name+str(s);q=G[key]
   G[key]=(q@v).rotation_difference(p[idx-1]-p[idx])@q
 # Lower the pelvis where both heels have to stay planted.
 for s in [-1,1]:
  h=r[51]@V((9*s,0,-3));dif=ankles[s]-root-h
  root.z=min(root.z,ankles[s].z-h.z+sqrt(max(0,81.92**2-dif.x**2-dif.y**2)))
 for s,l in [(-1,50),(1,46)]:
  base=root+r[51]@V((9*s,0,-3));ankle=ankles[s]
  axis=(ankle-base).normalized();d=min(81.98,max((ankle-base).length,3))
  pole=p[l-1]-p[l]+r[l-2]@V((0,-6,0))
  bend=(pole-axis*axis.dot(pole)).normalized()
  reach=(42**2-40**2+d*d)/(2*d)
  knee=base+axis*reach+bend*sqrt(max(0,42**2-reach**2))
  for name,j,goal in [('Thigh',l,knee-base),('Calf',l-1,ankle-knee)]:
   q=r[j]
   G[name+str(s)]=(q@V((0,0,-1))).rotation_difference(goal)@q
 # Grip follows the imported hand; relaxed and sprint clips have no weapon.
 if i in (0,17):G['Blade']=r[36]@rot(28,0,-35)
 elif i==1:G['Blade']=rot(11+7*sin(t*2*pi),0,-128+19*sin(t*2*pi))
 else:G['Blade']=r[36]
 grip=root+r[51]@V((0,0,6))+G['Body']@V((-19,0,30))+G['Arm-1']@V((-1,0,-28))+G['Elbow-1']@V((0,0,-29))
 axis=G['Blade']@V((0,-1,0));low=max(-1,min(0,(10-grip.z)/104))
 if axis.z<low:
  wish=V((axis.x,axis.y,0)).normalized()*sqrt(1-low*low)+V((0,0,low))
  G['Blade']=axis.rotation_difference(wish)@G['Blade']
 return root-V((0,0,94)),G
def mixed(i,t):
 offset,g=target(i,t);w=blend(i,t)
 if w<1:
  o,f=target(0,0)
  return o.lerp(offset,w),{k:f[k].slerp(q,w) for k,q in g.items()}
 return offset,g
def extra(i,t):
 p,r=sample(i,t if i<2 or i==17 else min(t,.75));w=blend(i,t)
 if w<1:
  _,idle=sample(0,0)
  r={k:idle[k].slerp(q,w) for k,q in r.items()}
 return {6:r[42],7:r[41],8:r[40],13:r[1],14:r[0],108:r[39],82:r[20],113:r[36],87:r[17]}
