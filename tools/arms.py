"""The weapons out of ue_arms.tscn (.cache/arms/arms.json) -> .cache/import/arms/Arms.glb with a material for every look, mats.json, the pictures, and Content/Data/arms.json with the tables they work by."""
import json, struct, os, shutil, numpy as np
from PIL import Image
D = json.load(open('.cache/arms/arms.json')); O = '.cache/import/arms/'; os.makedirs(O, exist_ok=True)
b = b''; bv = []; ac = []; meshes = []; mats = {}; nodes = []
def put(a, t, c, box=False):
    global b
    x = np.ascontiguousarray(a).tobytes(); b += b'\0' * (-len(b) % 4); bv.append(dict(buffer=0, byteOffset=len(b), byteLength=len(x))); b += x
    e = dict(bufferView=len(bv) - 1, componentType=c, type=t, count=a.size if t == 'SCALAR' else len(a))
    if box: e.update(min=a.min(0).tolist(), max=a.max(0).tolist())
    ac.append(e); return len(ac) - 1
for id, l in D['made'].items():
    pr = []
    for s in l:
        k = json.dumps(s['mat'], sort_keys=True)
        if k not in mats: mats[k] = 'A_%d' % len(mats)
        v = np.array(s['v'], 'f4').reshape(-1, 3); n = np.array(s['n'], 'f4').reshape(-1, 3); uv = np.array(s['uv'], 'f4').reshape(-1, 2) if s['uv'] else v[:, :2]
        i = np.array(s['i'], 'u4').reshape(-1, 3)[:, ::-1]
        pr.append(dict(attributes=dict(POSITION=put(v, 'VEC3', 5126, True), NORMAL=put(n, 'VEC3', 5126), TEXCOORD_0=put(uv, 'VEC2', 5126)), indices=put(i.reshape(-1), 'SCALAR', 5125), material=list(mats).index(k)))
    meshes.append(dict(name='arm_' + id, primitives=pr)); nodes.append(dict(mesh=len(meshes) - 1, name='arm_' + id))
g = dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=list(range(len(nodes))))], nodes=nodes, meshes=meshes, materials=[dict(name=n) for n in mats.values()], accessors=ac, bufferViews=bv, buffers=[dict(byteLength=len(b))])
j = json.dumps(g).encode(); j += b' ' * (-len(j) % 4); b += b'\0' * (-len(b) % 4)
open(O + 'Arms.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(b)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(b), b'BIN\0') + b)
json.dump({n: json.loads(k) for k, n in mats.items()}, open(O + 'mats.json', 'w'))
A = '../DeadHook/assets/'
for q in ('diff', 'nor_gl', 'arm'): Image.open(A + 'models/crowbar_01/textures/crowbar_01_%s_1k.webp' % q).convert('RGB').save(O + 'T_crowbar_%s.png' % q)
for f in os.listdir(A + 'tex/arms'):
    if f.endswith('.png'): shutil.copy(A + 'tex/arms/' + f, O + 'Pic_' + f)
json.dump({k: D[k] for k in D if k != 'made'}, open('Content/Data/arms.json', 'w', newline='\n'), separators=(',', ':'))
print(len(meshes), 'weapons', len(mats), 'looks', os.listdir(O))
