import sys, bpy as b, math, struct, os, io
from mathutils import Vector as V,Euler,Matrix,Quaternion as Q
from math import sin,cos,radians as rad,pi
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from vrdata import *
import retarget as lib
b.ops.wm.read_factory_settings(use_empty=True)
b.context.preferences.filepaths.save_version=0
sc=b.context.scene;sc.render.fps=60
sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=.01
maps=root/'Dev/vrmaps'
tiles=json.loads((maps/'rect.json').read_text())
def xyz(a):return np.column_stack((-a[:,0],a[:,2],a[:,1]))
def rot(x=0,y=0,z=0):return Euler((rad(x),rad(y),rad(z)),'XYZ').to_quaternion()
S=106.
nodes=g['nodes'];parents={}
for j,n in enumerate(nodes):
 for k in n.get('children',[]):parents[k]=j
J=[k for k in range(2,160)]
def name(k):
 return ('Strand_%03d'%k if nodes[k]['name'].startswith('HairJoint') else nodes[k]['name']) if k<160 else 'Edge'
def world(k):
 x,y,z=nodes[k].get('translation',[0.,0.,0.])
 return V((-x,z,y))*S+(world(parents[k]) if k in parents else V())
rest={k:world(k) for k in J}
# Palm centre, computed in the original extended T pose.
rest[160]=rest[113]+V((-5.0,-.15,-1.75))
parents[160]=113;J.append(160)
matlist=[]
def material(i):
 m=b.data.materials.new('Silk_%02d'%i)
 m.use_nodes=True;tree=m.node_tree;tree.nodes.clear()
 def node(t,x,y):
  a=tree.nodes.new('ShaderNode'+t);a.location=(x,y);return a
 def link(a,port,c,slot):tree.links.new(a.outputs[port],c.inputs[slot])
 tex=node('TexImage',-860,100);tex.image=b.data.images.load(str(maps/f'm{i}.png'));tex.image.pack()
 geom=node('NewGeometry',-860,-230)
 d=node('VectorMath',-650,-210);d.operation='DOT_PRODUCT';d.inputs[1].default_value=(-.47,-.59,.65);link(geom,'Normal',d,0)
 ramp=node('ValToRGB',-435,-215);r=ramp.color_ramp;r.interpolation='EASE'
 r.elements[0].position=.01;r.elements[0].color=(.84,.79,.9,1) if i<9 else (.54,.58,.75,1)
 r.elements[1].position=.16;r.elements[1].color=(1,1,1,1)
 link(d,'Value',ramp,'Fac')
 tint=[v**2.2 for v in tiles[i][4]]
 if i in (14,15):tint=[.034,.051,.115]
 if i==16:tint=[.88,.98,1.]
 if i==4:tint=[.08,.06,.14]
 mult=node('MixRGB',-435,130);mult.blend_type='MULTIPLY';mult.inputs[0].default_value=1;mult.inputs[2].default_value=(*tint,1)
 if i==9:
  attr=node('Attribute',-865,-495);attr.attribute_name='Legwear'
  knit=node('MixRGB',-632,250);knit.inputs[2].default_value=(.042,.049,.098,1)
  link(attr,'Fac',knit,0);link(tex,'Color',knit,1);link(knit,0,mult,1)
  # Solid navy tights are independent of the body texture's original cutout.
  mask=node('Math',-564,445);mask.operation='MAXIMUM'
  link(tex,'Alpha',mask,0);link(attr,'Fac',mask,1)
 else:link(tex,'Color',mult,1)
 c=node('MixRGB',-135,100);c.blend_type='MULTIPLY';c.inputs[0].default_value=1;link(mult,0,c,1);link(ramp,0,c,2)
 emit=node('Emission',90,100);link(c,0,emit,'Color')
 clip=node('Math',-143,352);clip.operation='GREATER_THAN';clip.inputs[1].default_value=.39;link(tex,'Alpha',clip,0)
 if i==9:link(mask,0,clip,0)
 clear=node('BsdfTransparent',91,286)
 mix=node('MixShader',343,141);link(clip,0,mix,0);link(clear,0,mix,1);link(emit,0,mix,2)
 out=node('OutputMaterial',560,141);link(mix,0,out,'Surface')
 m['tint']=tint;m['tile']=tiles[i][:4]
 return m
matlist=[material(i) for i in range(17)]
arm=b.data.armatures.new('Shino | VRoid')
rig=b.data.objects.new('ShinoRig',arm);sc.collection.objects.link(rig);b.context.view_layer.objects.active=rig
b.ops.object.mode_set(mode='EDIT')
for k in J:
 bn=arm.edit_bones.new(name(k));bn.head=rest[k];bn.tail=rest[k]+V((0,3,0))
 if k in parents:bn.parent=arm.edit_bones[name(parents[k])]
b.ops.object.mode_set(mode='OBJECT')
arm.display_type='STICK'
for mid,src in enumerate(g['meshes']):
 pr=src['primitives'];attr=pr[0]['attributes']
 pts=xyz(read(attr['POSITION']))*S;norm=xyz(read(attr['NORMAL']))
 uv=read(attr['TEXCOORD_0']);wi=read(attr['WEIGHTS_0']);ids=np.array(g['skins'][mid]['joints'])[read(attr['JOINTS_0'])]
 tris=np.concatenate([read(p['indices']).reshape(-1,3) for p in pr])
 slots=np.concatenate([np.full(len(read(p['indices']))//3,p['material'],np.int32) for p in pr])
 mesh=b.data.meshes.new(src['name']);mesh.from_pydata(pts.tolist(),[],tris.tolist());mesh.update()
 if mid==1:
  knit=mesh.attributes.new('Legwear','FLOAT','POINT')
  knit.data.foreach_set('value',((pts[:,2]<102)&(pts[:,2]>34)).astype('f'))
 obj=b.data.objects.new(['Shino.Face','Shino.Costume','Shino.Hair'][mid],mesh);sc.collection.objects.link(obj)
 for m in matlist:mesh.materials.append(m)
 mesh.polygons.foreach_set('material_index',slots);mesh.polygons.foreach_set('use_smooth',np.ones(len(slots),dtype=bool))
 mesh.normals_split_custom_set_from_vertices(norm.tolist())
 layer=mesh.uv_layers.new(name='TEXCOORD_0')
 cuv=uv[tris.flatten()].copy();cuv[:,1]=1-cuv[:,1]
 layer.data.foreach_set('uv',cuv.flatten())
 groups={k:obj.vertex_groups.new(name=name(k)) for k in sorted(set(ids.flatten()))}
 for j,row in enumerate(ids):
  for k,w in zip(row,wi[j]):
   if w>1e-5:groups[k].add([j],float(w),'ADD')
 if mid==0:
  obj.shape_key_add(name='Basis')
  for morph,index in [('Blink',12),('Focus',0),('Smile',2)]:
   a=obj.shape_key_add(name=morph);a.value=0
   delta=xyz(read(pr[0]['targets'][index]['POSITION']))*S
   a.data.foreach_set('co',(pts+delta).astype('f').flatten())
 mod=obj.modifiers.new('VRoid skin','ARMATURE');mod.object=rig;obj.parent=rig
print('MODEL BUILT',flush=True)
# Same sword geometry as the skill prototype, bound to a new palm socket.
file=open(root/'Content/ArcData/Sora.arc','rb')
magic,n,m,bones,count=struct.unpack('5i',file.read(20))
rows=np.fromfile(file,'<f4',n*11).reshape(n,11);idx=np.fromfile(file,'<i4',m).reshape(-1,3)
ids=np.where(rows[:,10].view('<i4')==16)[0]
polys=idx[np.isin(idx[:,0],ids)]-ids[0]
points=np.column_stack((-rows[ids,1]+20,-rows[ids,0],rows[ids,2]-73))+np.array(rest[160])
mesh=b.data.meshes.new('Arc Saber');mesh.from_pydata(points.tolist(),[],polys.tolist());mesh.update()
obj=b.data.objects.new('Shino.Sword',mesh);sc.collection.objects.link(obj);obj.parent=rig
group=obj.vertex_groups.new(name='Edge');group.add(list(range(len(points))),1,'REPLACE')
obj.modifiers.new('Sword socket','ARMATURE').object=rig
palette={}
for poly in mesh.polygons:
 color=tuple(rows[ids[poly.vertices[0]],6:10])
 if color not in palette:
  mt=b.data.materials.new('Edge');mt.diffuse_color=(*color[:3],1);mt.use_nodes=True
  bs=mt.node_tree.nodes.get('Principled BSDF');bs.inputs['Base Color'].default_value=mt.diffuse_color
  bs.inputs['Emission Color'].default_value=mt.diffuse_color;bs.inputs['Emission Strength'].default_value=color[3]*.64
  palette[color]=len(mesh.materials);mesh.materials.append(mt)
 poly.material_index=palette[color]
# Retarget from the seven existing combat clips. Global orientations are
# converted to local rotations on the unmodified VRM bind skeleton.
clips=['Idle','Run','Cut','Return','Orbit','Slip','Surge','Cinder','Rise','Comet','Needle','Reed','Dragon','Ward','StrafeLeft','StrafeRight','Retreat','Flinch']
frame=0
rotations={k:[] for k in J};moves=[]
def smooth(t):
 t=min(max(t,0),1);return t*t*(3-2*t)
# Ground contacts from the actual loafer soles, including lateral shoe roll.
shoe_pts={}
for s,foot in ((-1,157),(1,144)):
 shoe_pts[s]=[v.co-rest[foot] for v in b.data.objects['Shino.Costume'].data.vertices if v.co.z<7 and v.co.x*s>0]
for ci,title in enumerate(clips):
 length=struct.unpack('i',file.read(4))[0]
 track=np.fromfile(file,'<f4',length*bones*7).reshape(length,bones,7)
 sc.timeline_markers.new(title,frame=frame+1)
 for pos,pose in enumerate(track):
  frame+=1;t=pos/(length-1)
  phase=t*2*pi
  q=[Q((w,y,x,-z)).normalized() for a,h,c,x,y,z,w in pose]
  def target(i,point):
   a,h,c=pose[i,:3];return V((-h,-a,c))+q[i]@V(point)
  rootpos=target(0,(0,0,94))-V((0,0,94))
  # Shift the standing height to compensate for the different ankle lengths.
  # Keep the new loafer sole just above the ground at full knee extension.
  moves.append(rootpos+V((0,0,-.5)))
  power=(sin(t*pi)**2 if ci>=2 and ci not in (14,15,16) else .46 if ci in (1,14,15,16) else .10)
  flow=12*power+3*sin(phase)
  body=q[1];head=q[14]
  G={2:Q(),3:Q(),4:Q(),5:q[0],6:q[0].slerp(body,.44),7:q[0].slerp(body,.82),8:body,
     13:body.slerp(head,.53),14:head,160:q[16]}
  extras=lib.extra(ci,t) if ci in lib.sequences else {}
  G.update(extras)
  for s in (-1,1):
   sh,u,e,hand,th,kn,foot,arm0,leg0=(108,109,111,113,147,155,157,6,3) if s==-1 else (82,83,85,87,134,142,144,12,9)
   # From extended arms to the character's relaxed combat stance.
   G[sh]=extras.get(sh,body@rot(0,-s*(4+power*7),s*power*8))
   G[u]=q[arm0]@rot(0,s*90)
   G[e]=q[arm0+1]@rot(0,s*90)
   G[hand]=extras.get(hand,G[e]@rot(s*(7 if s==1 else -4),s*(6+power*8),9 if s==1 else -4))
   for fj in range(hand+1,hand+21):
    digit=((fj-hand-1)//4);joint=(fj-hand-1)%4
    curl=([56,73,54,0] if s<0 else [16+digit*4,18+power*18,9,0])[joint]
    if digit==4:curl=[29,20,20,0][joint]
    G[fj]=G[parents[fj]]@rot(0,s*curl,s*([19,15,8,0][joint] if digit==4 else 0))
   # Match the source foot path to the actual rest lengths. Roll on toe or heel.
   G[foot]=q[leg0+2]
   ankle=target(leg0+2,(9*s,0,9))
   base=rest[5]+moves[-1]+q[0]@(rest[th]-rest[5])
   sole=min((G[foot]@v).z for v in shoe_pts[s])
   ankle.z=max(-sole+.23,ankle.z+2.13)
   upper,lower=rest[kn]-rest[th],rest[foot]-rest[kn]
   axis=(ankle-base).normalized()
   d=min((ankle-base).length,upper.length+lower.length-.045)
   bend=q[leg0]@V((0,0,-42))
   pole=G[foot]@V((0,-1,0))
   bend=bend+pole*6
   plane=(bend-bend.dot(axis)*axis).normalized()
   reach=(upper.length_squared-lower.length_squared+d*d)/(2*d)
   knee=base+axis*reach+plane*math.sqrt(max(0,upper.length_squared-reach**2))
   for bone,seg,goal,source in [(th,upper,knee-base,q[leg0]),(kn,lower,ankle-knee,q[leg0+1])]:
    G[bone]=(source@seg).rotation_difference(goal)@source
   for idx in (th+2,th+4,th+6):
    G[idx]=q[0].slerp(G[th],.72)@rot(2+power*7,-s*(5+power*4),0)
  if ci in (9,13):
   # Reach for the rear grip on a planted guard and the overhead strike.
   blend=smooth(t/.2)*smooth((1-t)/.27)
   def fk(index):
    par=parents[index]
    return fk(par)+G[par]@(rest[index]-rest[par]) if index!=5 else rest[5]+moves[-1]
   base=fk(83)
   dest=fk(160)+G[160]@V((0,10,0))
   reach=dest-base
   upper,lower=rest[85]-rest[83],rest[87]-rest[85]
   length=min(reach.length-5,upper.length+lower.length-.22)
   if length>6:
    axis=reach.normalized()
    pole=V((1,.48,-1.33))
    plane=(pole-pole.dot(axis)*axis).normalized()
    along=(upper.length_squared-lower.length_squared+length*length)/(2*length)
    elbow=axis*along+plane*math.sqrt(max(0,upper.length_squared-along**2))
    for idx,seg,goal in [(83,upper,elbow),(85,lower,axis*length-elbow),(87,V((5,0,0)),axis)]:
     goalq=(G[idx]@seg).rotation_difference(goal)@G[idx]
     G[idx]=G[idx].slerp(goalq,blend)
    for fj in range(88,108):
     joint=(fj-88)%4
     curl=[43,63,34,0][joint] if fj<104 else [24,16,12,0][joint]
     G[fj]=G[parents[fj]]@rot(0,curl*blend+12*(1-blend),0)
  for k in range(19,82):
   parent=parents[k]
   depth=0;at=k
   while parents[at]!=14:at=parents[at];depth+=1
   long=44<=k<=77
   if long:
    rootang=6+power*26+(16 if ci in (1,14,15,16) else 0)
    wind=sin(phase-.54*depth+.11*at)
    signed=(-1 if ci==3 else 1)
    G[k]=G[parent]@rot((rootang if depth==0 else -rootang*.10)+wind*(2+power*3),
         2.0*cos(phase-.42*depth+at*.3)+signed*power*(3*sin(phase-depth*.4)),wind*2)
   else:
    G[k]=G[parent]@rot(1.4*sin(phase-.35*depth+at)*(.6+power),.8*cos(phase+at),0)
  for k in J:
   parent=parents.get(k)
   if k not in G:G[k]=G[parent]
   local=G[parent].inverted()@G[k] if parent else G[k]
   if rotations[k] and local.dot(rotations[k][-1])<0:local.negate()
   rotations[k].append(local)
sc.frame_start=1;sc.frame_end=frame
for k in J:
 p=rig.pose.bones[name(k)];p.rotation_mode='QUATERNION'
 if all(abs(v.w-1)<1e-7 for v in rotations[k]):continue
 for j,quat in enumerate(rotations[k]):
  p.rotation_quaternion=quat;p.keyframe_insert('rotation_quaternion',frame=j+1,group=p.name)
for j,location in enumerate(moves):
 p=rig.pose.bones[name(5)];p.location=location;p.keyframe_insert('location',frame=j+1,group='Root')
face=b.data.objects['Shino.Face']
face.active_shape_key_index=0
for sk in face.data.shape_keys.key_blocks:sk.value=0
for key,values in [('Blink',[(1,0),(47,0),(50,1),(54,0),(122,0),(125,1),(129,0),(320,0),(323,1),(327,0)]),('Focus',[(1,0),(176,0),(196,.37),(269,.29),(301,.11),(325,.36),(359,0),(380,.4),(474,.2),(502,.36),(562,.34),(frame,0)])]:
 for fr,val in values:
  a=face.data.shape_keys.key_blocks[key];a.value=val;a.keyframe_insert('value',frame=fr)
print('RETARGETED',frame,flush=True)
sc.frame_set(1)
def aim(o,p):o.rotation_euler=(V(p)-o.location).to_track_quat('-Z','Y').to_euler()
b.ops.object.camera_add(location=(142,-566,172));cam=b.context.object;sc.camera=cam
cam.data.type='ORTHO';cam.data.ortho_scale=217;aim(cam,(-32,0,84))
sc.world=b.data.worlds.new('Sky');sc.world.use_nodes=True
sc.world.node_tree.nodes.get('Background').inputs[0].default_value=(.12,.23,.34,1)
sc.view_settings.view_transform='Standard';sc.render.engine='CYCLES'
sc.cycles.samples=4;sc.cycles.transparent_max_bounces=18
sc.render.resolution_x=920;sc.render.resolution_y=900;sc.render.resolution_percentage=100
sc.render.image_settings.file_format='PNG'
for a in b.context.screen.areas:
 if a.type=='VIEW_3D':
  sp=a.spaces.active;sp.overlay.show_overlays=False;sp.shading.type='MATERIAL';sp.clip_end=5000
  sp.region_3d.view_perspective='CAMERA'
b.ops.object.select_all(action='DESELECT');rig.select_set(True);b.context.view_layer.objects.active=rig
sc.render.filepath=str(root/'Shots/Shino.png')
b.ops.wm.save_as_mainfile(filepath=str(root/'Art/Shino.blend'))
if '--bake-only' in sys.argv:sys.exit(0)
b.ops.render.render(write_still=True)
cam.data.ortho_scale=66;cam.location=(38,-430,165);aim(cam,(1,0,144))
sc.render.filepath=str(root/'Shots/Portrait.png')
sc.render.resolution_percentage=74;b.ops.render.render(write_still=True)
