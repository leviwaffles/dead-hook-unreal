import numpy as np
Z=np.load('.cache/new/under.npz'); t=Z['tri'].astype('f8'); N=np.cross(t[:,1]-t[:,0],t[:,2]-t[:,0]); t=t[np.linalg.norm(N,axis=1)>1e-8]
t.astype('<f4').tofile('.cache/scan/vis.bin')   # front: a>0 means ray against the normal
exec(open('.cache/new/leak2.py').read().split('import re\ndef track')[1].split('part=sys')[0].join(['def track','']))
with open('.cache/scan/seeds.txt','w') as f:
    for s in np.arange(0,1683,10.):
        (x,z),(a,b)=track(s); f.write(f'{x-b*2.6} -8.7 {z+a*2.6}\n')
