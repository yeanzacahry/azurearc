"""Bake the edited VRoid armature, full skin weights and facial keys to AzureArc."""
import bpy as b, numpy as np
from pathlib import Path
import struct,io,sys
from mathutils import Vector as V
base=Path(__file__).resolve().parents[1]
sc=b.context.scene
rig=b.data.objects['ShinoRig']
keys=list(rig.data.bones.keys())
print('BONE COUNT',len(keys))
slots={name:i for i,name in enumerate(keys)}
out=base/'Content/ArcData/Shino.skin'
if '--check' in sys.argv:out=base/'Dev/Check.skin'
buf=io.BytesIO()
def put(fmt,*args):buf.write(struct.pack('<'+fmt,*args))
def ue(v):return (-v[1],-v[0],v[2])
def xyz(a):return np.column_stack((-a[:,1],-a[:,0],a[:,2]))
def coords(vertices,att):
 a=np.empty((len(vertices),3),'f');vertices.foreach_get(att,a.ravel());return a
def group(i):return slots[i]
# Material-seamed UVs remain per corner. Vertex data are compacted by (geometry,UV,material).
vertices=[];inds=[]
for mid,objname in enumerate(['Shino.Face','Shino.Costume','Shino.Hair']):
 ob=b.data.objects[objname];mesh=ob.data;mesh.calc_loop_triangles()
 positions=xyz(coords(mesh.vertices,'co'));normal=xyz(coords(mesh.vertices,'normal'))
 keys2=mesh.shape_keys.key_blocks if mid==0 else {}
 blink=xyz(coords(keys2['Blink'].data,'co'))-positions if mid==0 else np.zeros_like(positions)
 aim=xyz(coords(keys2['Focus'].data,'co'))-positions if mid==0 else np.zeros_like(positions)
 mapping={}
 for tri in mesh.loop_triangles:
  mat=tri.material_index
  mt=mesh.materials[mat];left,top,w,h=mt['tile'];tint=list(mt['tint'])
  knit=mat==9 and 34<sum(positions[v,2] for v in tri.vertices)/3<102
  for loop,vi in zip(tri.loops,tri.vertices):
   uv=mesh.uv_layers[0].data[loop].uv
   key=(vi,mat,round(uv.x,5),round(uv.y,5),knit)
   if key not in mapping:
    v=mesh.vertices[vi];groups=sorted([(slots[ob.vertex_groups[t.group].name],t.weight) for t in v.groups if t.weight>.000001],key=lambda x:-x[1])[:4]
    assert groups,(objname,vi)
    groups.extend([(0,0)]*(4-len(groups)))
    total=sum(p for k,p in groups)
    assert total>.98
    u=(left+max(1.0,min(w-1,(uv.x%1. if uv.x>1. else uv.x)*w)))/4096
    v_=(top+max(1.0,min(h-1,(1-uv.y)*h)))/4096
    # A solid white region of the atlas allows a flat navy knit colour.
    color=tint
    if knit:
     u=1232/4096;v_=3408/4096;color=[.042,.049,.098]
    mapping[key]=len(vertices)
    vertices.append(struct.pack('<21f5i',*positions[vi],*normal[vi],*blink[vi],*aim[vi],u,v_,*color,*[x/total for k,x in groups],*[k for k,x in groups],mat))
   inds.append(mapping[key])
put('4i',1205,len(keys),len(vertices),len(inds))
for k in ('J_Bip_C_Hips','J_Bip_C_Head','Edge','J_Bip_R_Foot','J_Bip_L_Foot'):put('i',slots[k])
for i,k in enumerate(keys):
 bone=rig.data.bones[k];parent=slots[bone.parent.name] if bone.parent else -1
 assert parent<i
 flags=0
 if k.startswith('HairJoint') or k.startswith('Strand_'):flags|=1
 if any(a in k for a in ('UpperLeg','LowerLeg','Foot','Toe','Skirt')):flags|=2
 put('ii3f',parent,flags,*ue(bone.head_local))
buf.write(b''.join(vertices));buf.write(np.array(inds,dtype='<i4').tobytes())
marks=[sc.timeline_markers[name].frame for name in ['Idle','Run','Cut','Return','Orbit','Slip','Surge','Cinder','Rise','Comet','Needle','Reed','Dragon','Ward','StrafeLeft','StrafeRight','Retreat','Flinch']]+[sc.frame_end+1]
joints=[rig.pose.bones[k] for k in keys]
face=b.data.objects['Shino.Face'].data.shape_keys.key_blocks
for start,end in zip(marks,marks[1:]):
 put('i',end-start)
 for f in range(start,end):
  sc.frame_set(f)
  hip=rig.pose.bones['J_Bip_C_Hips']
  put('5f',*ue(hip.head-hip.bone.head_local),face['Blink'].value,face['Focus'].value)
  for j in joints:
   q=j.matrix.to_quaternion()
   put('4f',q.y,q.x,-q.z,q.w)
tmp=out.with_suffix('.tmp')
tmp.write_bytes(buf.getvalue())
tmp.replace(out)
print('SHINO BAKED',len(vertices),'vertices',len(inds)//3,'triangles',len(keys),'bones',len(buf.getvalue()),flush=True)
