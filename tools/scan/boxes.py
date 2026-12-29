import json,numpy as np
C_=json.load(open('Content/Data/city.json')); C=C_['sets']; DP=json.load(open('Content/Data/deep.json')); out=[]
c=np.array([[x,y,z] for x in(-.5,.5) for y in(-.5,.5) for z in(-.5,.5)]); F=[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)]; I=np.array([t for a,b,d,e in F for t in((a,b,d),(a,d,e))])
for n in C:
    if not n.startswith(('station','tunnels','spur','ramp','lot','den','camp','up_tunnel')): continue
    for q in C[n]['b']:
        q=np.array(q,float); P=(c*q[12:15])@q[:9].reshape(3,3)+q[9:12]
        if n in DP and 't' in DP[n]: t=np.array(DP[n]['t'],float); P=P@t[:9].reshape(3,3)+t[9:]
        out.append(P[I])
np.concatenate(out).astype('<f4').tofile('.cache/scan/box.bin')
