from pathlib import Path
import struct,json,numpy as np
root=Path(__file__).resolve().parents[1]
raw=(root/'Art/Models/vroid-sendagaya-shino.vrm').read_bytes()
n=struct.unpack_from('<I',raw,12)[0];g=json.loads(raw[20:n+20]);buf=raw[n+28:]
def data(j):
 v=g['bufferViews'][j];i=v.get('byteOffset',0);return buf[i:i+v['byteLength']]
def read(i):
 a=g['accessors'][i]
 return np.frombuffer(data(a['bufferView']),dtype={5126:'<f4',5123:'<u2',5125:'<u4',5121:'u1'}[a['componentType']],offset=a.get('byteOffset',0)).reshape(a['count'],-1)
if __name__=='__main__':
 for m in g['meshes']:
  print(set(t['attributes']['POSITION'] for t in m['primitives']))
  for mat in sorted(set(t['material'] for t in m['primitives'])):
   pr=[t for t in m['primitives'] if t['material']==mat]
   u=np.concatenate([read(t['attributes']['TEXCOORD_0'])[read(t['indices']).flatten()] for t in pr])
   print(mat,u.min(0),u.max(0))
 print('morph',g['meshes'][0]['primitives'][0]['targets'][12]);print(g['accessors'][g['meshes'][0]['primitives'][0]['targets'][12]['POSITION']])
 print('tex', [x['source'] for x in g['textures']])
