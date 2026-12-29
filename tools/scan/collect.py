# rays from the way of the trains to every side: where does one see (or walk) out?  leak.py [step]
import json,sys,os,struct,glob,numpy as np
sys.path.insert(0,'.cache/new'); import glb
C_=json.load(open('Content/Data/city.json')); C=C_['sets']
need={}; 
names=[n for n in C if n.startswith(('station','tunnels','spur','ramp','lot','den','camp','up_tunnel'))]
for n in names:
    for m in C[n]['m']: need[m['n']]=None
for f in glob.glob('.cache/import/City_*.glb')+['.cache/import/Deep_0.glb']:
    g,b=glb.load(f)
    for q in g['nodes']:
        if 'mesh' in q and need.get(q.get('name'),1) is None:
            T=[]
            for p in g['meshes'][q['mesh']]['primitives']:
                P=glb.acc(g,b,p['attributes']['POSITION']).astype('f8'); I=glb.acc(g,b,p['indices']).ravel(); T.append(P[I].reshape(-1,3,3))
            need[q['name']]=np.concatenate(T)
print('missing',[k for k,v in need.items() if v is None][:9])
tri=[]; own=[]; DP=json.load(open('Content/Data/deep.json')); print({n:[round(v,2) for v in DP[n]['t']] for n in DP if 't' in DP[n]})
for si,n in enumerate(names):
    for m in C[n]['m']:
        T=need[m['n']]
        if T is None: continue
        x=np.array(m['x'],float).reshape(-1,12)
        for q in x:
            W=T@q[:9].reshape(3,3)+q[9:]
            if n in DP and 't' in DP[n]: t=np.array(DP[n]['t'],float); W=W@t[:9].reshape(3,3)+t[9:]
            tri.append(W); own.append(np.full(len(T),si))
def quad(o,u,v):
    a=np.array(o,float); b=a+u; c=b+v; d=a+v
    return np.array([[a,b,c],[a,c,d],[a,c,b],[a,d,c]])
for d in C_['doors']:
    if d['set']=='up_tunnel' or d['set'].startswith('den'):
        q=np.array(d['xf']); R=q[:9].reshape(3,3); w=float(d['wide']); W=quad(q[9:]-(R[0]*w/2 if d['kind']=='roll' else 0),R[0]*w,R[1]*float(d['tall']))
        if d['set'] in DP: t=np.array(DP[d['set']]['t'],float); W=W@t[:9].reshape(3,3)+t[9:]
        tri.append(W); own.append(np.full(4,0))
tri=np.concatenate(tri).astype('f4'); own=np.concatenate(own); print(len(tri),'triangles',tri.min((0,1)),tri.max((0,1)))
box=[]
for n in names:
    for q in C[n]['b']: box.append(q[:15])
box=np.array(box,float)
np.savez('.cache/new/under.npz',tri=tri,own=own,box=box,names=np.array(names))
