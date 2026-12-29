# Small glyph sheet for the Chinese in-game display using engine fonts
from pathlib import Path
import re,struct
from PIL import Image,ImageFont,ImageDraw
root=Path(__file__).resolve().parents[1]
fonts=root.parent/'Epic Games/UE_5.9/Engine/Content/Slate/Fonts'
latin=ImageFont.truetype(str(fonts/'Roboto-Bold.ttf'),47)
han=ImageFont.truetype(str(fonts/'DroidSansFallback.ttf'),43)
chars=sorted(set(' 0123456789./-ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz'+''.join(re.findall('[一-鿿]',(root/'Source/AzureArc/ArcGame.cpp').read_text('utf8')))))
assert len(chars)<=256
img=Image.new('L',(1024,1024));draw=ImageDraw.Draw(img)
with open(root/'Content/ArcData/Glyphs.arc','wb') as f:
 f.write(struct.pack('<i',len(chars)))
 for j,ch in enumerate(chars):
  font=han if ord(ch)>127 else latin
  x,y=64*(j%16),64*(j//16)
  draw.text((x+6,y+48),ch,fill=255,font=font,anchor='ls',stroke_width=1 if font==han else 0)
  f.write(struct.pack('<if',ord(ch),font.getlength(ch)+1.3))
 f.write(img.tobytes())
