"""Takes the two bars under the ceiling out of what hangs in the bus (C_D0014, C_D8014). Reads and writes .cache/import/Busdoor.glb."""
import re, sys
s = open('Tools/busdoor.py', encoding='utf8').read(); exec(s[:s.index("C = '.cache/import/cars/'")]); import numpy as np
F = '.cache/import/Busdoor.glb'; g, b = load(F); o = Out(g, b)
for m in g['meshes']:
    if m['name'] not in ('C_D0014', 'C_D8014'): continue
    for i, p in enumerate(m['primitives']):
        V = tris(g, o.b, p); C = V[:, :, :3]; k = (abs(abs(C[:, :, 0]) - .62) < .03).all(1) & (abs(C[:, :, 1] - 2.62) < .03).all(1)
        if k.any(): m['primitives'][i] = o.prim(V[~k], p['material']); print(m['name'], g['materials'][p['material']]['name'], len(V), 'gone', int(k.sum()), C[k].reshape(-1, 3).min(0), C[k].reshape(-1, 3).max(0))
o.save(F)
