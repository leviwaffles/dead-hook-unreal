import numpy as np,sys
f=sys.argv[1]; p=np.loadtxt(f+'.pts'); print(p.min(0),p.max(0)); print(np.histogram(p[:,1],bins=[-25,-18,-14,-10,-7,-5,-2,0])[0])
m=np.loadtxt(f); d=m[:,6]; print(len(m),(d<0).sum()); q=(m[:,:3]+m[:,3:6]*d[:,None])[d>0]
c={}
for v in q: c.setdefault(tuple((v//2).astype(int)),[]).append(v)
print(len(c),'cells'); 
for k,v in sorted(c.items(),key=lambda x:-len(x[1]))[:int(sys.argv[2])]: v=np.array(v); print(len(v),v.min(0).round(2),v.max(0).round(2))
