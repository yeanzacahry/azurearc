# Animations at 60 Hz. Axes are +X actor left, -Y forward. Positions in cm.
sc.render.fps=60
sys.path.insert(0,str(base/'Art'))
import retarget as lib
clips=[('Idle',150),('Run',34),('Cut',26),('Return',28),('Orbit',42),('Slip',24),('Surge',48),('Cinder',34),('Rise',36),('Comet',54),('Needle',28),('Reed',30),('Dragon',42),('Ward',30),('StrafeLeft',32),('StrafeRight',32),('Retreat',36),('Flinch',20)]
def clamp(t):return max(0,min(1,t))
def smooth(t):
 t=clamp(t);return t*t*(3-2*t)
def ramp(t,a,b):return smooth((t-a)/(b-a))
def hump(t,a,b,c):return ramp(t,a,b)-ramp(t,b,c)
def track(t,*pts):
 # Cubic Hermite, monotonic slopes so a change of direction passes through zero speed
 for j in range(len(pts)-1):
  a,x=pts[j];b,y=pts[j+1]
  if t>b:continue
  def slope(k):
   if k==0 or k==len(pts)-1:return 0
   q,r=pts[k-1];u,v=pts[k];m,n=pts[k+1]
   d=(v-r)/(u-q);e=(n-v)/(m-u)
   return 2*d*e/(d+e) if d*e>0 else 0
  s=clamp((t-a)/(b-a))
  return x+(y-x)*smooth(s)+(slope(j)*(1-s)-slope(j+1)*s)*(b-a)*s*(1-s)
 return pts[-1][1]
def rot(x=0,y=0,z=0):return Euler((rad(x),rad(y),rad(z)),'XYZ').to_quaternion()
def pose(i,t):
 ph=2*pi*t;sn=sin(ph);co=cos(ph)
 # The unsheathed stance is asymmetrical, with most weight on the back leg.
 breathe=1 if i==0 else 0
 shift=2.0+1.6*sn*breathe;forward=-1;drop=4.8-.85*sn*breathe
 hip=-12+2*co*breathe;twist=-23+4*sn*breathe;lean=8-2*sn*breathe;bank=2;spin=0
 focus=2;nod=1+1.6*co*breathe
 shoulder=-49;arm=18+3*sn*breathe;elbow=26+2*co*breathe
 edge=-60+5*sn*breathe;elev=-36+3*co*breathe
 off=4;fan=24;fold=41;drive=0;whip=0
 feet={-1:[-17,16,0,0,-7],1:[15,-14,0,0,22]}
 if i==1:
  shift=-3*cos(ph-.65);forward=4;drop=6.5+3.8*cos(2*ph-2.1)
  hip=11*co;twist=-16*cos(ph-.25);lean=23+2*sn;bank=-4*co
  shoulder=-53+22*co;arm=6-36*cos(ph-.27);elbow=37-12*co
  edge=-124+23*cos(ph-.42);elev=-16-10*sn
  off=14+42*cos(ph-.17);fan=15-8*co;fold=66+17*sn
  drive=39+6*cos(2*ph-.8);whip=12*sn
  for k in (-1,1):
   u=(t+(.5 if k==1 else 0))%1
   # Stance 32 percent at 420 cm/s, then heel recovery and a forward drive.
   f=35-238*u if u<.32 else track(u,(.32,-41.16),(.41,-48),(.6,-28),(.84,26),(.96,37),(1,35))
   h=track(u,(0,1),(.06,0),(.25,0),(.39,12),(.53,33),(.68,22),(.93,4),(1,1))
   pitch=track(u,(0,-4),(.08,0),(.23,0),(.49,66),(.65,43),(.88,-12),(1,-4))
   feet[k]=[k*10,f,h,pitch,k*4]
 if i in (2,3):
  reverse=i==3;r=-1 if reverse else 1
  # Start the return stroke in the previous cut's follow-through.
  def cut(u):
   return track(u,(0,.78 if reverse else .45),(.17,.94),(.275,.62),(.405,-.09),(.56,-.9),(.65,-.98),(.77,-.81),(1,0))
  def motion(u):return -r*cut(u)
  brace=hump(t,0,.2,.42);load=hump(t,.13,.415,1)
  stay=1-ramp(t,.70,1)
  pre=1-ramp(t,0,.23) if reverse else 0
  hip=23*motion(t+.062)-12*(1-stay);twist=60*motion(t+.024)-23*(1-stay)
  lean=8+6*brace+(22 if reverse else 17)*load+5*pre
  bank=-r*9*load+4*motion(t);shift=2-8*motion(t+.04)
  forward=-1-6*brace+13*load+5*pre;drop=4.8+4*brace+9*load+4*pre
  focus=13*motion(t+.09);nod=-5*load
  arm=18+stay*((74 if reverse else 81)+r*motion(t)*(-18 if not reverse else 18)-18*brace)+5*pre
  elbow=26+34*brace-19*hump(t,.24,.4,.64)+14*hump(t,.49,.67,.95)
  shoulder=-19+56*motion(t-.025*stay)-30*(1-stay)
  edge=104*motion(t-.05*stay)-60*(1-stay)
  elev=-36+(36+(28 if not reverse else -38)*(-motion(t-.06)))*stay
  if reverse:elev=-36+(29+46*r*motion(t-.055))*stay
  if i==2:
   arm=18+(arm-18)*ramp(t,0,.245)
   elev=-36+(elev+36)*ramp(t,0,.22)
  if reverse:
   arm-=38*pre
   elev+=21*pre
  off=-6+48*motion(t-.02)*stay;fan=24+35*load;fold=41+23*brace-23*load
  drive=29*hump(t,.13,.55,1);whip=44*motion(t-.12)*stay
  step=hump(t,.06,.42,1)
  feet[-1]=[-17-5*step,16+19*step,9*hump(t,.04,.18,.35)+4*hump(t,.73,.83,1),-9*brace,-7+16*step]
  feet[1]=[15+6*step,-14-9*step,4*load,14*load,22]
 if i==4:
  # Transfer weight, pivot, leave the ground, then land through a bent knee.
  wind=hump(t,0,.18,.38);lift=hump(t,.18,.396,.59);land=hump(t,.45,.635,1)
  spin=track(t,(0,0),(.12,-12),(.26,42),(.43,214),(.60,345),(.71,370),(1,360))
  hip=-12-14*wind+12*lift+23*land;twist=-23-31*wind-24*lift+68*land
  lean=8+20*wind-6*lift+27*land;bank=12*wind-21*lift-13*land
  drop=4.8+12*wind-22*lift+14*land;forward=-1+9*land;shift=2+7*wind-11*land
  shoulder=-49-25*wind+28*lift+91*land;arm=18+36*wind+67*lift+50*land
  elbow=26+37*wind-19*lift+18*land
  edge=track(t,(0,-73),(.2,-126),(.33,-94),(.48,-38),(.63,63),(.74,92),(1,-60))
  elev=track(t,(0,-22),(.19,-24),(.32,24),(.48,7),(.65,-23),(.79,-13),(1,-36))
  off=4-50*wind+36*lift+50*land;fan=24+46*lift+32*land;fold=41+22*wind-32*lift
  focus=28*wind+14*lift-14*land;drive=35*lift+30*land;whip=63*hump(t,.18,.51,.94)
  feet[-1]=[-17-7*land,16+13*lift+17*land,48*lift+4*wind,-12*lift,-7+21*land]
  feet[1]=[15+12*lift+3*land,-14-18*lift-6*land,39*lift+6*land,37*lift+13*land,22]
 if i==5:
  brace=hump(t,0,.13,.33);air=hump(t,.08,.43,.76);spring=hump(t,.50,.75,1)
  drop=4.8+11*brace-6*air+14*spring;forward=-1-11*air+6*spring
  hip=-12-11*air;twist=-23-35*air+11*spring;lean=8+22*brace+13*air+28*spring
  bank=16*air-7*spring;shift=2+6*air;focus=-14*air
  arm=18-62*air;shoulder=-49-28*air;elbow=26-16*air
  edge=-60-75*air-24*spring;elev=-36+55*air;off=4+61*air;fan=24+22*air;fold=41-28*air
  drive=46*air+20*spring;whip=-37*air
  feet[-1]=[-17-7*air,16+14*air+15*spring,14*air+4*spring,8*air,-7]
  feet[1]=[15,-14-20*air,32*air+5*spring,52*air,22]
 if i==6:
  brace=hump(t,0,.14,.29);speed=hump(t,.10,.32,.61);finish=hump(t,.32,.54,1)
  arc=track(t,(0,-.36),(.21,-1),(.33,-.8),(.42,.15),(.53,1.05),(.69,.84),(1,-.31))
  hip=-12-21*brace+32*finish;twist=-23-32*brace-22*speed+83*finish
  lean=8+20*brace+47*speed+12*finish;drop=4.8+12*brace+19*speed+7*finish
  bank=18*speed-17*finish;shift=2+7*brace-12*finish;forward=-1+14*speed+8*finish
  arm=track(t,(0,18),(.19,-14),(.32,15),(.46,105),(.56,131),(.7,96),(1,18))
  shoulder=-18+72*arc-9*(1-finish);elbow=26-19*speed+20*finish
  edge=track(t,(0,-60),(.22,-143),(.35,-89),(.43,4),(.54,83),(.7,84),(1,-60))
  elev=track(t,(0,-36),(.21,-12),(.34,-19),(.44,13),(.52,55),(.71,38),(1,-36))
  off=4+52*brace-61*speed-34*finish;fold=41-36*speed+12*finish;fan=24+36*finish
  focus=18*arc;drive=48*speed+24*finish;whip=48*finish-12*speed
  feet[-1]=[-17-5*finish,16+20*speed+14*finish,13*speed,-12*speed,-7+13*finish]
  feet[1]=[15,-14-30*speed-8*finish,18*speed+6*finish,42*speed+12*finish,22]
 if 7<=i<=12:
  # The hips lead the shoulder, the grip leads the tip. Follow-through outlasts the strike.
  heavy=i<10
  last=i in (9,12)
  into=.55 if last else .422
  def beats(x,offset=0):
   return track(t-offset,(0,x[0]),(into*.56,x[1]),(into,x[2]),(into+.135,x[3]),(.79,x[4]),(1,x[5]))
  coil=hump(t,0,into*.55,into+.025)
  blow=hump(t,into*.52,into+.05,1)
  recover=hump(t,into+.025,into+.20,.98)
  power=1 if heavy else .72
  direction=-1 if i in (8,11) else 1
  shift=2+5*direction*coil-7*direction*blow
  hip=-12+direction*(-22*coil+32*blow)
  twist=-23+direction*(-35*coil+62*hump(t,into*.61,into+.11,1))
  bank=2+direction*power*(13*coil-17*blow)
  lean=8+power*(12*coil+26*blow+4*recover)
  focus=-8*direction*coil+direction*8*blow
  nod=3*coil-7*blow;forward=-1-8*coil+16*blow
  drop=4.8+power*(11*coil+14*blow+3*recover)
  off=4+41*coil-42*blow;fan=24+27*blow;fold=41+19*coil-22*blow
  drive=34*blow+12*recover;whip=direction*48*hump(t,into*.63,into+.22,1)
  elbow=26+34*coil-20*blow+17*recover
  if i==7: # high diagonal cleave
   arm=beats([18,112,96,67,49,18]);shoulder=beats([-49,-73,-21,39,23,-49])
   edge=beats([-60,-134,-10,84,73,-60],.022)
   elev=beats([-22,43,5,-29,-14,-22],.028)
  if i==8: # sweep up through the opposite shoulder
   arm=beats([48,41,78,121,92,18]);shoulder=beats([20,14,-33,-74,-56,-49])
   edge=beats([62,84,9,-84,-106,-60],.015)
   elev=beats([-18,-20,-6,42,32,-22])
  if i==9: # spring up, accelerate down, absorb the weight
   air=hump(t,.11,.36,.56)
   drop-=29*air;drop+=6*recover
   twist=-23-19*coil+22*blow
   arm=beats([67,143,66,41,38,18]);shoulder=beats([-46,-11,-4,-9,-23,-49])
   edge=beats([-70,-44,-6,6,-12,-60]);elev=beats([26,108,-14,-38,-28,-22])
   lean+=9*recover
   elbow+=15*blow
  if i in (10,12): # point first, accelerate through the centreline and draw back
   arm=beats([18,9,83,88,34,18]);shoulder=beats([-49,-52,-5,-3,-40,-49])
   elbow=beats([26,84,7,7,73,26])
   edge=beats([-60,-14,1,3,-26,-60]);elev=beats([-16,4,-3,4,22,-16])
   hip=-12-24*coil+27*blow;twist=-23-28*coil+33*blow
   off=4+61*coil-45*blow
   if last:
    lean+=14*blow;forward+=9*blow;drop+=8*blow
    elev=beats([-16,27,-11,2,36,-16])
  if i==11:
   arm=beats([36,64,79,83,48,18]);shoulder=beats([-18,24,-24,-86,-69,-49])
   edge=beats([0,86,5,-106,-120,-60],.022);elev=beats([4,13,0,12,13,-16])
  step=blow
  feet[-1]=[-17-6*step,16+18*step,13*hump(t,.04,into*.52,into)+6*hump(t,.71,.86,1),-8*coil,-7+15*step]
  feet[1]=[15+4*coil,-14-11*step,6*blow+7*hump(t,into+.12,.77,1),18*blow,22]
  if i==9:
   feet[-1][2]+=28*air;feet[1][2]+=39*air;feet[1][3]+=27*air
 if i==13:
  hold=hump(t,0,.23,1)**.47
  drop+=12*hold;lean+=13*hold;twist+=24*hold
  arm+=46*hold;elbow+=36*hold;shoulder+=44*hold
  edge+=126*hold;elev+=78*hold
  off+=41*hold;fold+=23*hold;fan-=12*hold
  drive+=12*hold;whip+=13*hold
 # Heel-to-toe roll, plus a short sliding plant rather than moving every foot with the pelvis.
 if i in (2,3,7,8,10,11,12):
  land=.54 if i==12 else .42
  lock=hump(t,0,.16,land+.10)
  feet[1][1]+=7*lock
  feet[-1][1]+=9*hump(t,.09,land-.07,land+.23)
  feet[-1][2]+=2*hump(t,.07,.23,land)
 if i==1:
  lean-=3;bank+=2*sin(ph-.7);nod=-1.5*cos(2*ph-.8)
 if i==0:
  shoulder+=3.8*sin(ph-.3);fold+=3*sin(ph-.56)
  focus+=4*sin(ph);nod+=1.8*sin(ph-.35);bank+=2.5*sin(ph-.7)
  twist+=3*sin(ph-.42);arm+=3*sin(ph-.64)
  edge+=4*sin(ph-.87)
 if i in (14,15,16):
  # 168 cm per lateral cycle, 194 cm retreat. The stance foot moves at
  # the negative of the actor velocity along the combat movement axis.
  side=1 if i==14 else -1 if i==15 else 0
  retreat=not side
  shift=2+side*3.1+2.5*cos(ph-.38)
  forward=1+2.1*sin(ph-.25)-retreat*2
  drop=11+2.7*cos(2*ph-1.55)+.8*sin(ph)
  hip=-9+8*cos(ph-.55)+side*6
  twist=-13-10*cos(ph-.81)+side*9
  bank=side*10-3*co;lean=11+2.8*cos(2*ph-.46)-retreat*12
  focus=side*3+2*sn;nod=-1.7*cos(2*ph-1.1)
  drive=14+5*cos(2*ph-.47);whip=side*19+5*sin(ph)
  arm=33-13*cos(ph-.32);shoulder=-33-9*co
  elbow=42+12*sin(ph-.42);off=16+24*cos(ph-.28)
  fan=31+6*co;fold=51+12*sn
  edge=-43+9*cos(ph-.72);elev=-7+7*sin(ph-.42)
  for k in (-1,1):
   u=(t+(.5 if k==1 else 0))%1
   contact=.31 if retreat else .235
   dist=194 if retreat else 168
   # Hermite swing preserves contact speed at both ends.
   if u<=contact: offset=(contact*.5-u)*dist; lift=0
   else:
    v=(u-contact)/(1-contact)
    offset=dist*(contact*.5-u+smooth(v))
    lift=(22 if retreat else 15)*sin(pi*v)**2
   if retreat:
    feet[k]=[k*(11+lift*.13),-offset,lift,(-14*sn if k<0 else 14*sn)*lift/22,k*9]
   else:
    feet[k]=[k*22+side*offset,-k*11,lift,12*lift/15,k*8+side*15]
 # Solve the two leg chains from the intended foot contacts. Knees bend toward the toes.
 root=V((shift,-forward,-drop));H=rot(z=hip)
 G={'Hips':H,'Body':rot(lean*.84,bank,twist),'Head':rot(nod+.26*lean,bank*.22,focus)}
 for k in (-1,1):
  x,f,h,pitch,angle=feet[k]
  foot=rot(pitch,0,angle)
  ankle=V((x,-f,9+h))
  base=V((0,0,94))+root+H@V((9*k,0,-3))
  delta=ankle-base
  d=min(delta.length,81.98)
  axis=delta.normalized();pole=rot(z=angle)@V((0,-1,0))
  plane=(pole-axis.dot(pole)*axis).normalized()
  reach=(42**2-40**2+d*d)/(2*d)
  knee=base+axis*reach+plane*math.sqrt(max(0,42**2-reach**2))
  def aim(v):
   z=-v.normalized();u=pole.cross(axis).normalized();y=z.cross(u).normalized()
   return Matrix((u,y,z)).transposed().to_quaternion()
  G['Thigh'+str(k)]=aim(knee-base)
  G['Calf'+str(k)]=aim(ankle-knee)
  G['Foot'+str(k)]=foot
  G['Tail'+str(k)]=H@rot(6+drive+4*sin(ph+k)*breathe,-k*(6+.37*drive),whip*.72+k*(4+drive*.1))
 # Global arm rotations. Roll the forearm into each cut before the edge catches up.
 G['Arm-1']=rot(-arm,7,shoulder)
 G['Elbow-1']=rot(-arm-elbow,6,shoulder+elbow*.36)
 G['Arm1']=rot(-off,-fan,twist*.46)
 G['Elbow1']=G['Arm1']@rot(-fold,8,0)
 wrist=(V((0,0,94))+root+H@V((0,0,6))+G['Body']@V((-19,0,30))+G['Arm-1']@V((-1,0,-28))+G['Elbow-1']@V((0,0,-29)))
 elev=max(elev,-math.degrees(math.asin(clamp((wrist.z-6)/105))))
 G['Blade']=rot(-elev,bank*.65,edge)
 G['Stream']=G['Body']@rot(12+drive*.73+5*sin(ph-.8)*breathe,5+whip*.31,whip+9*sin(ph-.43)*breathe-14)
 if i in lib.sequences:
  root,imported=lib.mixed(i,t)
  G.update(imported);spin=0
  G['Stream']=G['Body']@rot(16+drive*.48,5+whip*.22,whip*.7-14)
  for k in (-1,1):G['Tail'+str(k)]=G['Hips']@rot(7+drive,-k*(6+.34*drive),whip*.62)
 for name,bn in rig.pose.bones.items():
  bn.rotation_mode='QUATERNION'
  q=G[bn.parent.name].inverted()@G[name] if bn.parent else rot(z=spin)@G[name]
  if t>0 and q.dot(bn.rotation_quaternion)<0:q.negate()
  bn.rotation_quaternion=q
  bn.keyframe_insert('rotation_quaternion')
 p=rig.pose.bones['Hips'];p.location=rot(z=spin)@root;p.keyframe_insert('location')
