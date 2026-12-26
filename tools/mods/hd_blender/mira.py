import json,sys,os,numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from hdrig import Rig
js,mod=sys.argv[1:3]; J=json.load(open(js)); r=Rig(mod+'/HD_%s.skin.hdrig'%J['id'])
hs=[i for i,n in enumerate(J['names']) if n in('neck','head')]; print([(i,J['names'][i],int(J['joint'][i]),int(r.par[i]),r.T0[i].round(0).tolist()) for i in hs][:8])
h=max((i for i in hs),key=lambda i:r.T0[i][1]); 
def p(R): v=(np.array([0,0,1.])@r.R0[h].T)@R; return '%d'%round(np.degrees(np.arcsin(v[1]))),v.round(2).tolist()
R,T=r.world(next(c for c in r.clips if c['kind']==0),0); print('su espera',p(R[h]))
for c in J['clips']:
    if c['name'][2:] in('STANCE','WALK','DUCK','HIPUNCH','UPPERCUT','VICTORY','BLOCK','HIBLOCK','RUN','HIKICK'): print(c['name'],[p(np.array(f['hd']).reshape(-1,12)[h,:9].reshape(3,3)) for f in c['frames']])
