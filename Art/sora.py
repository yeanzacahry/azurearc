import bpy as b, math, struct, os, sys, bmesh
from math import sin,cos,pi,radians as rad
from mathutils import Vector as V,Euler,Matrix
from pathlib import Path
base=Path(__file__).resolve().parents[1]
folder=base/'Content/ArcData'
folder.mkdir(exist_ok=True,parents=True)
b.ops.wm.read_factory_settings(use_empty=True)
b.context.preferences.filepaths.save_version=0
sc=b.context.scene
sc.unit_settings.system='METRIC'
sc.unit_settings.scale_length=.01
sc.render.fps=30
palette={'ink':'12152c','navy':'242844','steel':'414975','ice':'abc3ee','snow':'edefff','white':'ffffff','aqua':'43ffe3','teal':'0998aa','sea':'075273','gold':'ffb651','darkgold':'ad5845','skin':'ffceaf','lip':'a24c56','orange':'ff5438','hair':'7377af','violet':'9973ff'}
mats={}
def rgb(key):
 return tuple((int(palette[key][i:i+2],16)/255)**2.2 for i in (0,2,4))
for k in palette:
 m=b.data.materials.new(k)
 m.diffuse_color=(*rgb(k),1)
 m.use_nodes=True
 bs=m.node_tree.nodes.get("Principled BSDF")
 bs.inputs['Base Color'].default_value=m.diffuse_color
 bs.inputs['Roughness'].default_value=.6
 if k=='aqua':
  bs.inputs['Emission Color'].default_value=m.diffuse_color
  bs.inputs['Emission Strength'].default_value=1.1
 mats[k]=m
bones={};vs=[];fs=[];cs=[];ws=[]
def bone(name,p,parent=None):
 global active
 active=name;bones[name]=(V(p),parent)
def face(inds,c):
 fs.append(tuple(inds));cs.append(c)
def loft(c,rows,n=16,phase=0):
 # Cross sections x,y,z, horizontal and depth radii
 start=len(vs)
 for j,(x,y,z,w,d) in enumerate(rows):
  for i in range(n):
   a=i*2*pi/n+phase
   vs.append((x+w*cos(a),y+d*sin(a),z));ws.append(active)
   if j:
    h=start+j*n+i;l=start+j*n+(i+1)%n
    face([h-n,l-n,l,h],c)
 end=len(vs)-n
 face(range(start+n-1,start-1,-1),c);face(range(end,end+n),c)
def ball(c,pos,size,n=12):
 x,y,z=pos;w,d,h=size
 loft(c,[(x,y,z+h*sin(a),w*cos(a),d*cos(a)) for a in [-1.54,-1.18,-.82,-.42,0,.42,.82,1.18,1.54]],n)
def line(c,p,q,r,s=None,n=8):
 p,q=V(p),V(q);v=(q-p).normalized();u=v.orthogonal().normalized();t=v.cross(u)
 start=len(vs)
 for a,w in [(p,r),(q,r if s is None else s)]:
  for j in range(n):
   h=j*2*pi/n;vs.append(tuple(a+(u*cos(h)+t*sin(h))*w));ws.append(active)
 for i in range(n):
  j=start+i;k=start+(i+1)%n;face([j,k,k+n,j+n],c)
 face(reversed(range(start,start+n)),c);face(range(start+n,start+2*n),c)
def gem(x,y,z,w,h,c='gold'):
 loft(c,[(x,y,z-h,.05,.04),(x,y,z,w,w*.54),(x,y,z+h,.05,.04)],4)
def rings(c,rows,x=0,n=16):
 loft(c,[(x,y,z,w,d) for z,w,d,y in rows],n)
bone('Hips',(0,0,94))
rings('navy',[(84,12,9,0),(89,16,11,0),(97,15,10,0),(107,12,8,0)])
rings('ink',[(93,16.7,11.6,0),(100,16,10.8,0)])
rings('gold',[(98,16.4,11,0),(99,16.4,11,0)])
gem(0,-11,96,4,5);gem(0,-12.6,96,2.5,3,'aqua')
bone('Body',(0,0,100),'Hips')
rings('ink',[(97,14,10,0),(109,12,8.5,0),(125,17,10.8,-1),(132,19,9,0),(137,16,7,0),(140,7,6,0)])
rings('skin',[(133,5,5,0),(151,5.5,5,0)])
rings('snow',[(108,13,9.3,0),(121,17,12,-1),(128,18.5,12,-1),(135,18,8,0),(139,8,6,0)])
rings('steel',[(105,13.7,9,0),(110,13.6,9.7,0)])
for s in [-1,1]:
 line('navy',(s*14,-7,136),(0,-13.6,119),2.9,1)
 line('gold',(s*11,-9.7,135),(0,-14.8,121),.9,.4)
 line('navy',(s*11,6,136),(0,11.6,111),2.3,.8)
 line('gold',(s*11,7.2,136),(0,12.3,111),.7,.5)
gem(0,12.8,122,4.8,8,'navy');gem(0,14.6,122,2.7,5,'aqua')
rings('sea',[(131,17,11,0),(136,20,11.5,0),(144,10,8,0)])
rings('teal',[(134,18,12,0),(138,16,12,0),(142,12,9,0)])
rings('aqua',[(137,17,12.3,0),(138,16.5,12.3,0)])
gem(0,-13,134,3,5)
for s in [-1,1]:
 bone('Tail'+str(s),(s*10,6,97),'Hips')
 loft('sea',[(s*22,21,42+7*s,.3,.3),(s*19,18,58,7,2),(s*15,13,80,8,4),(s*11,6,98,6,6)])
 line('gold',(s*22,21,42+7*s),(s*26,18,58),.4,1)
 line('teal',(s*23,18,58),(s*17,9,94),1.7,2)
 gem(s*19,20.4,60,2,6,'aqua')
 bone('Thigh'+str(s),(s*9,0,91),'Hips')
 x=s*9
 rings('ink',[(48,5,5,0),(55,6,6,0),(76,8.1,8,0),(88,8.6,9,0),(93,6,7,0)],x)
 rings('steel',[(69,8,8,0),(73,8.4,8.3,0)],x)
 rings('gold',[(72,8.55,8.45,0),(73,8.65,8.5,0)],x)
 rings('navy',[(79,9.4,9.6,0),(88,9.5,10,0),(94,7,7,0)],x)
 ball('ink',(x,0,49),(5.6,5.5,6))
 bone('Calf'+str(s),(x,0,49),'Thigh'+str(s))
 rings('navy',[(7,4,5,0),(15,4,4,0),(36,6.3,6.5,1),(48,5.5,5,0)],x)
 rings('steel',[(14,4.8,5,0),(35,6.8,7,1),(44,6,6,0)],x)
 rings('gold',[(40,6.6,6.8,.3),(41,6.5,6.7,.3)],x)
 gem(x,-5.7,46,5.7,8,'ice')
 gem(x,-8.3,46,2.6,5,'teal')
 line('aqua',(x,7.8,35),(x,5,14),.95,.35)
 bone('Foot'+str(s),(x,0,9),'Calf'+str(s))
 rings('ink',[(.6,6,11,-5),(4,6,11.4,-5),(7,5.5,11,-5),(11,4.5,6,0),(15,4.4,4.4,0)],x)
 rings('gold',[(2,6.2,11.6,-5),(3,6.2,11.6,-5)],x)
 rings('teal',[(10,5.1,6.6,0),(13,5,5.8,0)],x)
 bone('Arm'+str(s),(s*19,0,130),'Body')
 x=s*20
 rings('navy',[(101,4,4,0),(116,5,5.5,0),(132,6,7,0),(135,4,5,0)],x)
 rings('snow' if s==1 else 'steel',[(117,6,6,0),(123,7,8,0),(131,7.2,8,0),(136,5,6,0),(137,2,3,0)],x)
 rings('gold',[(119,6.6,7,0),(121,7,7.8,0)],x)
 ball('ink',(x,0,102),(4.6,4.6,5))
 bone('Elbow'+str(s),(x,0,102),'Arm'+str(s))
 rings('ink',[(76,3.6,3.6,0),(100,4.5,4.5,0),(104,3.8,4,0)],x)
 rings('steel',[(80,4,4,0),(96,5.7,6,0),(99,5,5.4,0)],x)
 rings('aqua',[(83,4.8,4.8,0),(85,5,5,0)],x)
 rings('gold',[(97,6,6,0),(99,5.8,5.8,0)],x)
 ball('ink',(x,0,73),(4.2,4.1,6))
 for j in range(4):
  ball('navy',(x+s*1,-3,69+j*2.1),(2.6,2.2,1.3),8)
 ball('steel',(x-s*3,-2,74),(1.8,2.5,3),8)
bone('Head',(0,0,142),'Body')
rings('skin',[(142,2.3,3,-6),(144,6,6,-4),(149,10,9.2,-2),(155,11.3,10.6,-1),(162,11.8,11.4,0),(169,9,9,0),(173,4,6,0)],n=32)
for s in (-1,1):
 ball('skin',(s*10.9,0,152),(2,1.5,3.5))
 gem(s*11.9,-1,147,1.2,3.4,'gold')
 x=s*4.85
 ball('white',(x,-10.25,154.5),(3.55,1.09,2.35))
 ball('ink',(x,-11.1,154.55),(1.93,.6,2.32))
 ball('teal',(x,-11.48,154.14),(1.58,.39,1.78))
 ball('ink',(x,-11.75,154.7),(.96,.35,1.33))
 ball('aqua',(x,-11.78,153.35),(1,.21,.54))
 ball('white',(x-.72,-12.08,155.35),(.59,.22,.59))
 line('ink',(s*1.7,-11.53,155.6),(s*6,-11.74,156.83),.21,.56)
 line('ink',(s*6,-11.74,156.83),(s*9.1,-9.65,157.15),.57,.08)
 line('navy',(s*2,-11.45,158.56),(s*7.8,-9.3,160.56),.28,.49)
 line('lip',(0,-10.95,147.35),(s*1.85,-10.53,147.68),.19,.08)
ball('skin',(0,-11.3,150.3),(.65,.7,.69))
rings('ice',[(143,7,5,6),(148,12,8,5),(157,13.5,11,3),(162,13.6,13,.5),(170,11,11,1),(174,7,8,1),(176,1,1,1)],n=24)
for j in range(13):
 a=(j-6)*.286
 def lock(z,r,w,d,bias=0):
  return (r*sin(a+bias),r*cos(a+bias),z,w,d)
 loft(['hair','ice','ice','snow'][j%4],[lock(138+(j%4)*2,16,.12,.15,.11),lock(151,12.3,3.5,3.3),lock(166,10.5,4.4,4.4),lock(173,5,3,3),lock(175,2,.3,.3)],8)
for j in range(-4,5):
 x=j*2.7;h=[150,157,159,157,153,160,158,155,149][j+4]
 loft('snow' if j%3 else 'ice',[(x-2,-13+abs(x)*.33,h,.1,.1),(x,-12+abs(x)*.26,162,3.1,2.1),(x*.87,-8.2+abs(x)*.14,170-abs(j)*.78,4,3.7),(x*.5,-1,175,2.5,2.45),(x*.28,0,176,.1,.25)],9)
for s in (-1,1):
 line('gold',(s*10,-10,161),(s*13.8,-5,166),.6,.8)
 gem(s*13,-7,164,1.5,3.4,'teal')
bone('Stream',(0,10,137),'Body')
for j in (-1,1):
 loft('teal' if j==1 else 'aqua',[(j*19,36,98+7*j,.2,.1),(j*15,32,110+6*j,4,1.2),(j*6,21,128,4,1.2),(0,9,139,3,3)])
bone('Blade',(-20,0,73),'Elbow-1')
# Sword in rest points down -Y
def sword(c,profile):
 start=len(vs)
 for j,(y,z,w,d) in enumerate(profile):
  for dx,dz in [(w,0),(0,d),(-w,0),(0,-d)]:
   vs.append((-20+dx,-y,73+z+dz));ws.append(active)
  if j:
   for i in range(4):
    k=start+j*4+i;l=start+j*4+(i+1)%4
    face([k-4,l-4,l,k],c)
 face(reversed(range(start,start+4)),c);face(range(len(vs)-4,len(vs)),c)
line('navy',(-20,17,73),(-20,-13,73),1.7)
for i in range(-15,11,4): line('gold',(-20,-i,73),(-20,-i-1,73),1.82)
ball('gold',(-20,16,73),(2.6,3,2.6))
line('gold',(-20,-6,63),(-20,-13,83),1.8,1.3)
sword('ice',[(10,0,1.5,4),(26,0,1.1,3.2),(85,2,1,2.3),(104,6,.01,.02)])
sword('aqua',[(13,-.6,1.75,1.6),(26,-.6,1.4,1.1),(84,1.5,1.25,1.4),(103,5.8,.04,.04)])
sword('gold',[(8,0,2,5),(16,1,2.3,5),(29,2,.15,.6)])
gem(-22.4,-14,73,1.42,3,'teal')
mesh=b.data.meshes.new('Sora')
mesh.from_pydata(vs,[],fs);mesh.update()
ob=b.data.objects.new('Sora | Tideguard',mesh);sc.collection.objects.link(ob)
for m in mats.values(): mesh.materials.append(m)
for p,c in zip(mesh.polygons,cs):
 p.material_index=list(mats).index(c)
 p.use_smooth=c not in ['gold','ice','steel','aqua']
arm=b.data.armatures.new('Rig');rig=b.data.objects.new('Rig',arm);sc.collection.objects.link(rig)
b.context.view_layer.objects.active=rig
b.ops.object.mode_set(mode='EDIT')
for k,(p,par) in bones.items():
 bn=arm.edit_bones.new(k);bn.head=p;bn.tail=p+V((0,5,0))
 if par:bn.parent=arm.edit_bones[par]
b.ops.object.mode_set(mode='OBJECT')
for k in bones:
 ob.vertex_groups.new(name=k).add([i for i,v in enumerate(ws) if v==k],1,'REPLACE')
ob.modifiers.new('Pose','ARMATURE').object=rig
ob.parent=rig
rig.hide_render=True
arm.display_type='STICK'
exec(compile((base/'Art/motion.py').read_text('utf-8'),'motion.py','exec'))
def ue(v):return (-v.y,-v.x,v.z)
with open(folder/'Sora.arc','wb') as f:
 def write(fmt,*args):f.write(struct.pack('<'+fmt,*args))
 mesh.calc_loop_triangles()
 write('5i',901,len(vs),3*len(mesh.loop_triangles),len(bones),len(clips))
 colors=['ink']*len(vs)
 for poly,c in zip(fs,cs):
  for j in poly:colors[j]=c
 for v,w,c in zip(mesh.vertices,ws,colors):
  write('10fi',*ue(v.co),*ue(v.normal),*rgb(c),4.0 if c=='aqua' else 1.,list(bones).index(w))
 for tri in mesh.loop_triangles:write('3i',*tri.vertices)
 frame=1
 for i,(name,n) in enumerate(clips):
  sc.timeline_markers.new(name,frame=frame)
  write('i',n+1)
  for j in range(n+1):
   sc.frame_set(frame);pose(i,j/n);b.context.view_layer.update()
   for k in bones:
    m=rig.pose.bones[k].matrix@arm.bones[k].matrix_local.inverted()
    q=m.to_quaternion()
    write('7f',*ue(m.translation),q.y,q.x,-q.z,q.w)
   frame+=1
sc.frame_end=frame-1
sc.frame_set(1)
print('SORA',len(vs),len(mesh.loop_triangles),len(bones),sc.frame_end)
def aim(o,p):o.rotation_euler=(V(p)-o.location).to_track_quat('-Z','Y').to_euler()
b.ops.object.camera_add(location=(213,-540,191));cam=b.context.object
sc.camera=cam;cam.data.type='ORTHO';cam.data.ortho_scale=227;aim(cam,(-32,0,85))
for p,power,color in [((-185,-255,310),1300000,(1,.86,.73)),((140,-165,190),590000,(.58,.78,1)),((30,165,224),1800000,(.32,1,.97))]:
 b.ops.object.light_add(type='AREA',location=p);l=b.context.object;l.data.energy=power;l.data.color=color;l.data.shape='DISK';l.data.size=170;aim(l,(0,0,92))
b.ops.mesh.primitive_plane_add(size=6000,location=(0,0,-1.8))
b.context.object.name='Stage';b.context.object.data.materials.append(mats['navy'])
sc.world=b.data.worlds.new("Dawn");sc.world.color=(.22,.24,.38)
sc.render.engine='CYCLES';sc.cycles.samples=6;sc.cycles.use_denoising=True
sc.render.resolution_x=760;sc.render.resolution_y=840;sc.render.resolution_percentage=100
sc.render.image_settings.file_format='PNG';sc.render.filepath=str(base/'Shots/Sora.png')
for a in b.context.screen.areas:
 if a.type=='VIEW_3D':
  sp=a.spaces.active;sp.overlay.show_overlays=False;sp.shading.color_type='MATERIAL';sp.clip_end=5000
  sp.region_3d.view_perspective='CAMERA'
b.ops.object.select_all(action='DESELECT');rig.select_set(True);b.context.view_layer.objects.active=rig
b.ops.wm.save_as_mainfile(filepath=str(base/'Art/Sora.blend'))
if '--bake-only' not in sys.argv:b.ops.render.render(write_still=True)


