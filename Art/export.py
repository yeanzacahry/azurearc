"""From Sora.blend to UE. Rigid parts are assigned to one bone each."""
from pathlib import Path
import bpy as b
import io, struct, sys
sc=b.context.scene
rig=b.data.objects['Rig']
obj=b.data.objects['Sora | Tideguard']
mesh=obj.data
keys=['Hips','Body','Tail-1','Thigh-1','Calf-1','Foot-1','Arm-1','Elbow-1','Tail1','Thigh1','Calf1','Foot1','Arm1','Elbow1','Head','Stream','Blade']
assert set(keys)==set(rig.data.bones.keys())
markers=[sc.timeline_markers[name].frame for name in ['Idle','Run','Cut','Return','Orbit','Slip','Surge','Cinder','Rise','Comet','Needle','Reed','Dragon','Ward','StrafeLeft','StrafeRight','Retreat','Flinch']]+[sc.frame_end+1]
assert all(2<=f2-f1<=900 for f1,f2 in zip(markers,markers[1:]))
base=Path(__file__).resolve().parents[1]
out=base/'Content/ArcData/Sora.arc'
if '--check' in sys.argv: out=base/'Dev/Check.arc'
data=io.BytesIO()
def put(fmt,*args):data.write(struct.pack('<'+fmt,*args))
def xyz(x):return -x.y,-x.x,x.z
mesh.calc_loop_triangles()
put('5i',901,len(mesh.vertices),3*len(mesh.loop_triangles),len(keys),18)
material=[0]*len(mesh.vertices)
for poly in mesh.polygons:
 for j in poly.vertices:material[j]=poly.material_index
for v in mesh.vertices:
 k=obj.vertex_groups[max(v.groups,key=lambda g:g.weight).group].name
 m=mesh.materials[material[v.index]]
 put('10fi',*xyz(v.co),*xyz(v.normal),*m.diffuse_color[:3],4 if m.name=='aqua' else 1,keys.index(k))
for tr in mesh.loop_triangles:put('3i',*tr.vertices)
for start,end in zip(markers,markers[1:]):
 put('i',end-start)
 for frame in range(start,end):
  sc.frame_set(frame)
  for name in keys:
   m=rig.pose.bones[name].matrix@rig.data.bones[name].matrix_local.inverted()
   q=m.to_quaternion()
   put('7f',*xyz(m.translation),q.y,q.x,-q.z,q.w)
temp=out.with_suffix('.tmp')
temp.write_bytes(data.getvalue())
temp.replace(out)
print('EXPORT OK',len(keys),len(mesh.vertices),len(data.getvalue()),out)
