from PIL import Image
"""Sheeva as Mortal Kombat 11 has her, ready to convert: one mesh in pieces (Blender thins them), her sequences, her faces, her pictures"""
import json,sys,threading
from cara import *
from paint import sheet
PIECES=[('SHE_SKIN_E',None),('SHE_FACE_A',['Face']),('SHE_FACE_A_EyesMouth',['Eyes','Mouth']),('SHE_HAIR_A',['Hair']),('SHE_HornsEarrings',['Horns'])]
MATS=['Suit','Cloth','Metal','Skin','Face','Eyes','Mouth','Hair','Horns']
def geometry():
    names=[];par=[];loc=[]
    for w,_ in PIECES:
        z=np.load(w+'.npz',allow_pickle=True); nn=[str(x) for x in z['names']]; used={nn[i] for i in np.unique(z['B'][z['W']>0])}
        need=set(); P=[] if z['P'].dtype==object else z['P']
        if not len(P): print(w,'sin padres',used); assert used<=set(names); continue
        for i,n in enumerate(nn):
            if n in used or w=='SHE_SKIN_E' or n in('Jaw','LeftEye','RightEye'):
                while i not in need: need.add(i); i=int(P[i])
        for i,n in enumerate(nn):
            if n in names or i not in need: continue
            names.append(n); par.append(names.index(nn[z['P'][i]]) if i else 0); loc.append(z['L'][i])
    out={'names':np.array(names),'P':np.array(par),'L':np.array(loc)}
    for q,(w,m) in enumerate(PIECES):
        z=np.load(w+'.npz',allow_pickle=True); nn=[str(x) for x in z['names']]; to=np.array([names.index(x) if x in names else 0 for x in nn]); I=z['I'].reshape(-1,3); mt=np.concatenate([np.full(s[3],i) for i,s in enumerate(z['S'])]); mt=mt+(0 if m is None else MATS.index(m[0]))
        out.update({f'V{q}':z['V'],f'U{q}':z['U'],f'B{q}':to[z['B']],f'W{q}':z['W'],f'I{q}':I,f'M{q}':mt})
    np.savez('out/geo.npz',**out); print('huesos',len(names),[len(out[f'I{q}']) for q in range(5)])
def faces():
    z=np.load('SHE_FACE_A.npz'); V=z['V'].astype(float); O=morphs(); D={n:sum(delta(O,a,len(V))*v for a,v in q.items()) for n,q in POSES.items() if n not in('jaw','brow')}
    J=delta(O,'jaw_drop',len(V)); s=np.linalg.norm(J,axis=1); chin=np.where(s>.72*s.max())[0]; o={}
    zz=np.load('out/geo.npz'); 
    for n,d in D.items():
        a=POSES[n].get('jaw_drop',0); R,t=rigid(V[chin],V[chin]+J[chin]*a,np.ones(len(chin))) if a else (np.eye(3),np.zeros(3)); o[n]={'R':R.ravel().tolist(),'t':t.tolist()}
    # the jaw's own turn and place from its parent, as the sequences have them
    N=[str(x) for x in zz['names']]; L=zz['L']; Pp=zz['P']; WR=[];WT=[]
    def Q(q):
        x,y,z_,w=q/np.linalg.norm(q); return np.array([[1-2*(y*y+z_*z_),2*(x*y-z_*w),2*(x*z_+y*w)],[2*(x*y+z_*w),1-2*(x*x+z_*z_),2*(y*z_-x*w)],[2*(x*z_-y*w),2*(y*z_+x*w),1-2*(x*x+y*y)]])
    def quat(m):
        w=max(1+m[0,0]+m[1,1]+m[2,2],1e-9)**.5/2; return [float(x) for x in((m[2,1]-m[1,2])/4/w,(m[0,2]-m[2,0])/4/w,(m[1,0]-m[0,1])/4/w,w)]
    U=[]
    for i in range(len(N)):
        r=Q(L[i,:4].astype(float)); t=L[i,4:]
        if i: t=WT[Pp[i]]+WR[Pp[i]]@t; r=WR[Pp[i]]@r
        WR.append(r);WT.append(t)
    j=N.index('Jaw'); up=Pp[j]; print('mandibula en',WT[j].round(1),'de',N[up])
    # half turns have no safe w: the root of the numbers is the bone's own, turned
    def qm(a,b): x,y,z_,w=a; X,Y,Z,Wq=b; return [w*X+x*Wq+y*Z-z_*Y,w*Y-x*Z+y*Wq+z_*X,w*Z+x*Y-y*X+z_*Wq,w*Wq-x*X-y*Y-z_*Z]
    for n,x in o.items():
        R=np.array(x['R']).reshape(3,3); t=np.array(x['t']); T1=R@WT[j]+t; lr=WR[up].T@R@WR[up]; q=quat(lr); x['q']=[float(v) for v in qm(q,L[j,:4])]; x['t']=(WR[up].T@(T1-WT[up])).tolist()
    print(o['Attack3']['q'],L[j])
    np.savez('out/face.npz',**D); json.dump(o,open('out/jaw.json','w')); print('caras',list(D))
def anims():
    A=load('CHAR_SHE_ScriptAssets.xxx'); s10=lambda v,h,l:((v>>l)&((1<<(h-l+1))-1))-(((v>>h)&1)<<(h-l+1))
    want={n:'/'+n for n in 'Stance WalkFwd_Loop WalkBwd_Loop Stance2Duck Duckstance Duck2Stance Block_Into Block_Loop Block_Out DuckBlock_Into DuckBlock_Loop DuckBlock_Out'.split()}; want.update(RunFwd='Generic_RunFwd',EndOfRound_Winner_Taunt='EndOfRound_Winner_Taunt_1',Getup_Back_FeetFacing='Getup_Back_FeetFacing_Out',Duck_BackPunch='/Duck_BackPunch_1',Duck_BackPunch_Out='/Duck_BackPunch_1_Out'); O={}
    for name,w in want.items():
        k=[k for k in range(len(A.ex)) if A.cls(k)=='AnimSequence' and A.path(k).endswith(w)]
        if not k: print('no hay',w,[A.path(k).split('/')[-1] for k in range(len(A.ex)) if A.cls(k)=='AnimSequence' and re.search('Duck.*Punch|Uppercut',A.path(k)) and 'Victim' not in A.path(k)][:12]); continue
        b=raw(A,k[0]); o,p=props(A,b); d=b[p:]; ver,size,frames,length,anims,cnt=struct.unpack_from('<fIIfII',d); nm=o['TrackBoneNames'][2]; c,=struct.unpack_from('<I',nm); N=[A.names[struct.unpack_from('<I',nm,4+i*8)[0]] for i in range(c)]
        assert anims==1; nh=cnt&511; q=24; H=[]
        while True:
            t,k2,n,z0=struct.unpack_from('<BBHI',d,q)
            if len(H)>=nh or z0: break
            H.append((t|((k2&1)<<8),(k2>>2)&3,k2>>4,n&0x7fff)); q+=8
        extra=(((cnt>>9)&127)+((cnt>>16)&255)); q=24+(nh+extra)*8; tr={}
        for t,kind,pack,n in H:
            K=[]
            if pack==0:
                w4=4 if kind==1 else 3
                for i in range(n): f=struct.unpack_from('<%dfi'%w4,d,q); q+=(w4+1)*4; K.append([f[-1],list(f[:-1])])
            elif pack==1:
                for i in range(n):
                    if kind==1: a,e=struct.unpack_from('<ii',d,q); K.append([(e>>16)&0xffff,[s10(a,11,0)/2048,s10(a,23,12)/2048,((a>>20)&~15|(e&15))/2048,s10(e,15,4)/2048]])
                    else: f=struct.unpack_from('<Hhhh',d,q); K.append([f[0],[x/(32 if kind==0 else 4096) for x in f[1:]]])
                    q+=8
            elif pack==2:
                def three(sk,a,b_,c_): v=[a/2048,b_/2048,c_/2048]; v.insert(sk,max(0,1-sum(x*x for x in v))**.5); return v
                for i in range(n):
                    a,e,g=struct.unpack_from('<iii',d,q+(i>>1)*12); odd=i&1
                    if kind==1: K.append([(e>>16)&1023,three((e>>26)&3,(e>>20)&~255|(g&255),s10(g,19,8),g>>20)] if odd else [(e>>6)&1023,three((e>>4)&3,s10(a,11,0),s10(a,23,12),(a>>20)&~15|(e&15))])
                    else: x=g if odd else a; K.append([e&0xffff if odd else (e>>16)&0xffff,[s10(x,10,0)/32,s10(x,21,11)/32 if 0 else s10(x,20,11)/32,(x>>21)/32]])
                q+=(n+1)//2*12
            else: raise Exception((name,kind,pack))
            if t<len(N): tr.setdefault(N[t],{})[['pos','rot','scale'][kind]]=K
        if 0: qs=[sum(x*x for x in v)**.5 for a in tr.values() for _,v in a.get('rot',[])]
        mono=all(k1[i][0]<k1[i+1][0] for a in tr.values() for k1 in a.values() for i in range(len(k1)-1)); print(name,frames,round(length,2),'pistas',len(tr),'en orden',mono,'sobra',len(d)-q,'caderas',tr['Hips'].get('pos',[[0,0]])[0][1])
        O[name]=dict(name=name,frames=frames,length=length,tracks=tr)
    json.dump(O,open('out/seq.json','w'))
def pictures():
    # colour (what that game shades), and the sheet: normal x, y, how rough, shade
    N=2048
    def pic(n,size): 
        w=info(find(n))[0]; m=0
        while w>>m>size: m+=1
        return np.asarray(picture(find(n),m)[0].convert('RGBA').resize((size,size))).astype(np.uint8)
    def put(name,rgb,a=None): 
        a=np.full(rgb.shape[:2],255,'u1') if a is None else a; Image.fromarray(np.dstack([rgb[...,:3].astype('u1'),a.astype('u1')])).save(f'out/{name}.tga')
    def lit(name,norm,rma,size,ao=2):
        n=pic(norm,size); r=pic(rma,size); put(name+'_sheet',np.dstack([n[...,0],n[...,1],n[...,3]]),np.maximum(r[...,ao],1)); print(name,'rugosidad',n[...,3].mean().round(),'metal',r[...,1].mean().round(),'sombra',r[...,2].mean().round())
    # her maroon: the package has one palette alone for this costume (its red);
    # the others' colours are read off that game's own pictures of them, against
    # the red one's: the cloth is the palette's ramps 4 and 12
    ic=lambda n:np.asarray(Image.open(f'out/SHE_Skin_{n:03d}.png').convert('RGBA')).astype(float)
    r0,r1=ic(59),ic(65); on=(r0[...,0]>1.8*r0[...,1])&(r0[...,3]>200)&(np.abs(r0-r1)[...,:3].sum(2)>25); red=np.median(r0[on][:,:3],0); k=np.median(r1[on][:,:3],0)/red; print('granate sobre rojo',k.round(3))
    C=sheet('SHE_SKIN_E',1,(1,))[0].astype(np.float32); I=np.asarray(picture(find('SHE_SKIN_E/Textures/SHE_SKIN_E_ID'),1)[0].convert('RGBA'))[...,2]; rr=np.clip(np.floor(I/16.47),0,15).astype(int); cl=(rr==4)|(rr==12)
    C[cl]=np.clip(C[cl]*k,0,255); L=((C[cl]/255)**2.2); mean=(L@[.2126,.7152,.0722]).mean(); print('tela',C[cl].mean(0).round(),cl.mean().round(3))
    z=np.zeros(C.shape[:2]+(3,),'u1'); z[cl]=(1,255,0); Image.fromarray(z).resize((1024,1024),0).save('out/SKIN_zones.png')
    want={2:(44,66,128),3:(140,108,34),4:(120,52,122),5:(44,98,52),6:(108,106,104)}
    open('out/SKIN.tints','w',newline='\n').write('# HD MODELS: the other colours (hdtints.js)\nzones ZONES\nmain 1\n'+''.join('tint 1 %d %s 1\n'%(n,' '.join('%.3f'%((v/255)**2.2/mean) for v in c)) for n,c in want.items()))
    put('SKIN',C.astype('u1')); lit('SKIN','SHE_SKIN_E_Norm','SHE_SKIN_E_RMA',N)
    put('FACE',pic('SHE_FACE_A_Color',N)); lit('FACE','SHE_FACE_A_Norm','SHE_FACE_A_RMA',N)
    put('EYES',pic('SHE_Sclera_Color',1024))
    k='SHE_HAIR_A_'; h=lambda n:np.asarray(dds(fetch('GEARASSETS_SHE_ScriptAssets',info(find(k+n))[3],0,TB),2048,2048,98).convert('RGBA').resize((1024,1024))); c=h('Color'); r=h('RPA'); print('pelo',c.reshape(-1,4).mean(0).round(),r.reshape(-1,4).mean(0).round()); put('HAIR',c,c[...,3])
    put('HORNS',pic('SHE_Horns_Earrings_Color',1024)); lit('HORNS','SHE_Horns_Earrings_Norm','SHE_Horns_Earrings_RMA',1024)
    for q in('Color','ID','Tone'): x=pic('SHE_Horns_Earrings_'+q,1024); print(q,x.reshape(-1,4).mean(0).round())
if __name__=='__main__':
    {'g':geometry,'f':faces,'a':anims,'p':pictures}[sys.argv[1]]()
