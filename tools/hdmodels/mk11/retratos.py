import sys,os,numpy as np
from PIL import Image,ImageDraw,ImageFilter
P=sys.argv[1]+'/'; O='retratos/'; os.makedirs(O,exist_ok=True)
def back(rgb):
    y,x=np.mgrid[0:256,0:256]; d=np.hypot((x-128)/150,(y-100)/190).clip(0,1); k=(1-d)**1.1+.10; return Image.fromarray((np.array(rgb,float)[None,None]*k[...,None]*1.25).clip(0,255).astype('u1')).convert('RGBA')
def tower(im): o=Image.new('RGBA',(256,256)); o.paste(im.resize((192,236),Image.LANCZOS),(0,0)); return o
K=Image.open('ui/ui_i_UniCHAR_Kitana_M_color.jpg').convert('RGB'); m=Image.new('L',K.size,0)
ImageDraw.Draw(m).polygon([(60,486),(62,440),(88,470),(118,420),(145,345),(165,330),(195,290),(225,180),(235,80),(262,0),(425,0),(455,40),(472,130),(478,290),(530,310),(590,370),(660,486)],fill=255); m=m.filter(ImageFilter.GaussianBlur(5)); b=(118,0,604,486)
g=Image.fromarray((255*(np.asarray(K)/255.)**.8).astype('u1')); kc=g.crop(b).resize((256,256),3); km=m.crop(b).resize((256,256),3)
S=Image.new('RGB',(6*256,512))
for k in range(1,7):
    e='' if k==1 else f'_C{k}'
    for r,id in enumerate(('KITANA','SHEEVA')):
        src=P+f'{id}@HD_{id}{e}.png' if id=='KITANA' else P+f'{id}{e}.png'; q=np.asarray(Image.open(src).convert('RGB'),float)[1:5].reshape(-1,3); c=np.median(q,0); c=c/max(c.max(),1)*(165 if c.max()-c.min()>12 else 120); o=back(c if id=='KITANA' else c*.7)
        if id=='KITANA': bg=Image.fromarray((255-(255-np.asarray(o.convert('RGB'),float))*(255-np.asarray(kc,float))/255).astype('u1')); o=Image.composite(kc,bg,km).convert('RGBA')
        else: o.alpha_composite(Image.open(f'out/ret_C{k}.png').convert('RGBA').resize((256,256),3))
        o.save(O+f'{id}@HD_{id}{e}.png'); tower(o).save(O+f'{id}@HD_{id}{e}_T.png'); S.paste(o.convert('RGB'),((k-1)*256,r*256))
S.save('retratos.png')
