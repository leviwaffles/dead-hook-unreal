import numpy as np,subprocess,os,shutil
S='.cache/scan/'; base=np.fromfile(S+'vis.bin','<f4').reshape(-1,3,3)
c=np.array([[x,y,z] for x in(0,1) for y in(0,1) for z in(0,1)],'f8')
F=[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)]; I=np.array([t for a,b,d,e in F for t in((a,b,d),(a,d,e))])
# out from the middle, the way the scan calls it the front: a = u.(d x v) > 0 for a ray coming in
T=c[I]-.5; n=np.cross(T[:,1]-T[:,0],T[:,2]-T[:,0]); out=(n*T.mean(1)).sum(1)>0; 
b0=base[:200000]; 
def cubes(L,s): L=np.array(L,float).reshape(-1,3); return ((L[:,None,None,:]+c[I][None])*s).reshape(-1,3,3)
I2=I.copy(); I2[~out]=I2[~out][:,[0,2,1]]; I=I2   # all outward now
cur=base; add=[]; NB=len(base); os.environ['NB']=str(NB); banned=set()
for k,(s,r) in enumerate([(.2,900),(.2,700),(.1,700),(.05,900),(.05,900),(0,1200)]):
    allc=np.concatenate([cubes(L,z) for z,L in add]).astype('f4') if add else np.zeros((0,3,3),'f4'); np.concatenate([base,allc]).astype('<f4').tofile(S+'cur.bin'); os.environ['SEED']=str(k)
    a=[os.path.abspath(S+'scan.exe'),S+'cur.bin',S+'seeds.txt',str(r),'60000',S+'cur.txt',S+'box.bin',S+'holes.txt']+([str(s)] if s else [])
    print(s,subprocess.run(a,capture_output=True,text=True).stdout.replace('\n',' | '),end=' ')
    bad=np.loadtxt(S+'cur.txt.bad',ndmin=1); n=0
    if len(bad):
        c0=np.bincount(((bad-NB)//12).astype(int),minlength=sum(len(L) for _,L in add)); j=0
        for q,(z,L) in enumerate(add): b=c0[j:j+len(L)]>0; j+=len(L); n+=b.sum(); banned|={(z,*map(int,v)) for v in L[b]}; add[q]=(z,L[~b])
    print('in the way:',n,flush=True)
    if s: L=np.loadtxt(S+'cur.txt.plug',ndmin=2).reshape(-1,3); L=np.array([v for v in L if (s,*map(int,v)) not in banned]).reshape(-1,3); add.append((s,L))
import pickle; pickle.dump(add,open(S+'plugs.pkl','wb')); print([(z,len(L)) for z,L in add])
