import re
import tex,sys
from ls import *
import tex as X
P=sys.argv[1]; X.T=load(P+'.xxx'); X.TB=X.table(P); T=X.T
import struct
from PIL import Image,ImageDraw
ks=[k for k in range(len(T.ex)) if 'Texture2D'==T.cls(k) and re.search(sys.argv[2],T.path(k))]; I=[]
for k in ks:
    try:
        w,h,f,key,o,b,p=X.info(k); d=X.fetch(P,key,0,X.TB); r=len(d)/(w*h); 
        if not I: print(w,h,f,r)
        im=X.dds(d,w,h,{1.0:98,0.5:71}[r]); I.append((T.path(k).split('/')[-1],im.convert('RGBA')))
    except Exception as e: print(T.path(k),repr(e)[:80])
n=10; s=180; o=Image.new('RGB',(n*s,((len(I)+n-1)//n)*(s+14)),(70,70,70)); D=ImageDraw.Draw(o)
for i,(a,im) in enumerate(I):
    im.save(f'out/{a}.png'); j=im.copy(); j.thumbnail((s,s)); o.paste(j,(i%n*s,i//n*(s+14)+14),j); D.text((i%n*s,i//n*(s+14)),a,fill=(255,255,255))
o.save('ico.png'); print(len(I))
