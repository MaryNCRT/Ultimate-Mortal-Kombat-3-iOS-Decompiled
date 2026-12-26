import json,sys,os,numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from hdrig import Rig
js,mod=sys.argv[1:3]; J=json.load(open(js)); r=Rig(mod+'/HD_%s.skin.hdrig'%J['id']); n=J['names'].index('neck'); h=next(i for i,x in enumerate(J['names']) if x=='head' and J['joint'][i]); s=int(r.par[n])
def d(T): f=lambda a,b:((T[b]-T[a])/np.linalg.norm(T[b]-T[a])).round(2).tolist(); return 'espalda',f(int(r.par[s]),n),'cuello',f(n,h)
R,T=r.world(next(c for c in r.clips if c['kind']==0),0); print(J['id'],'su espera',*d(T))
for c in J['clips']:
    if c['name'][2:] in('STANCE','DUCK','DUCKLOKICK','DUCKPUNCH','WALK'): f=c['frames'][0]; print(c['name'],*d(np.array(f['hd']).reshape(-1,12)[:,9:]))
