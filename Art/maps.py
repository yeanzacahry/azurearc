# Pack VRM texture tiles without rescaling. uv_rect gives (left, top, width, height) in pixels.
from vrdata import *
from PIL import Image
import io
tiles=[(2048,3584),(1024,3072),(3072,2048),(3072,2304),(3072,2560),(1024,3584),(0,3072),(0,2048),(3072,2816),(0,0),(2048,0),(3072,3072),(0,3584),(2560,3072),(1024,2048),(2048,2048),(2560,2048)]
out=root/'Dev/vrmaps';out.mkdir(exist_ok=True)
atlas=Image.new('RGBA',(4096,4096))
info=[]
for i,(x,y) in enumerate(tiles):
 props=g['extensions']['VRM']['materialProperties'][i]
 tid=props['textureProperties']['_MainTex']
 img=g['images'][g['textures'][tid]['source']]
 source=data(img['bufferView'])
 a=Image.open(io.BytesIO(source)).convert('RGBA')
 (out/f'm{i}.png').write_bytes(source)
 w,h=a.size
 assert x+w<=4096 and y+h<=4096
 for u,v,p,q,*_ in info:assert x+w<=u or y+h<=v or x>=u+p or y>=v+q,(i,x,y,u,v,p,q)
 atlas.paste(a,(x,y))
 info.append([x,y,w,h,props['vectorProperties']['_Color'][:3]])
print('atlas',len(info))
(out/'rect.json').write_text(json.dumps(info))
atlas.save(out/'T_Shino.png',compress_level=2)
