import json,sys,os,numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from hdrig import Rig
js,mod=sys.argv[1:3]; J=json.load(open(js)); r=Rig(mod+'/HD_%s.skin.hdrig'%J['id']); tri=np.array(J['tri']).reshape(-1,3)
l=J['mats'][0] ; body=np.unique(tri[int(l[1]):int(l[1])+int(l[2])]) if J['id']=='KABAL' else np.arange(r.nv)
print('nucleo',len(body),'de',r.nv); d=[]
hd=[i for i,n in enumerate(J['names']) if n in('neck','head') and J['joint'][i]]
for c in J['clips']:
    for f in c['frames']:
        h=np.array(f['hd']).reshape(-1,12); v=r.skin(h[:,:9].reshape(-1,3,3),h[:,9:])[body]; o=np.array(f['own']).reshape(-1,3)
        a=(v[:,1].min(),v[:,1].max(),o[:,1].min(),o[:,1].max()); d.append((a[1]-a[0])/(a[3]-a[2]))
        if c['name'][2:] in('STANCE','WALK','DUCK','HIPUNCH','BLOCK','HIBLOCK','UPPERCUT','VICTORY'): print(c['name'],f['k'],'HD %.0f..%.0f  juego %.0f..%.0f  razon %.3f'%(*a,d[-1]))
print('mediana',np.median(d))
R,T=r.world(next(c for c in r.clips if c['kind']==0),0); v=r.skin(R,T)[body]; print('su espera',v[:,1].min(),v[:,1].max())
