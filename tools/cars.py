"""Cars for the import: fix the glb names so every car keeps its own; also the rain mesh.  Writes .cache/import/cars/*.glb and cars.json"""
import json, struct, numpy as np, os
G = '../DeadHook/assets/cars/'; O = '.cache/import/cars/'; D = json.load(open(G + 'cars.json')); V = 'assets/cars/'; D.update(json.load(open(V + 'cars.json')) if os.path.exists(V + 'cars.json') else {}); KINDS = list(D) # the vans have fronts of their own here (vans.py)
def write(p, g, b):
    j = json.dumps(g).encode(); j += b' ' * (-len(j) % 4); b += b'\0' * (-len(b) % 4); open(p, 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(b)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(b), b'BIN\0') + b)
for k in KINDS:
    d = open((V if os.path.exists(V + k + '.glb') else G) + k + '.glb', 'rb').read(); n = struct.unpack('<I', d[12:16])[0]; g = json.loads(d[20:20 + n]); b = d[28 + n:]
    for x in g['nodes']:
        x['name'] = '%s_%s' % (k, x['name']); x.pop('translation', None); x.pop('rotation', None)
        if 'mesh' in x: g['meshes'][x['mesh']]['name'] = x['name']
    write(O + k + '.glb', g, b)
import re
spec = {}
for l in open('../DeadHook/scripts/cars/car_specs.gd', encoding='utf8'):
    m = re.match(r'\s*"(\w+)": (\{"name".*\}),?\s*$', l)
    if m: spec[m[1]] = json.loads(m[2])
for k in KINDS: D[k]['spec'] = spec[k]
os.makedirs('Content/Data', exist_ok=True); Had = json.load(open('Content/Data/cars.json')) if os.path.exists('Content/Data/cars.json') else {}; Had.update({k: D[k] for k in KINDS}); json.dump(Had, open('Content/Data/cars.json', 'w')) # the motorcycles and the bus put themselves in there (bikes.py, basebus.py); json.dump({k: D[k] for k in KINDS}, open(O + 'cars.json', 'w'))
# rain: one quad a drop; uv0 = corner, uv1 and uv2 = where in the box, how fast
N = 7000; r = np.random.default_rng(5); s = r.random((N, 4), dtype='f4'); q = np.array([[-.5, -.5], [.5, -.5], [.5, .5], [-.5, .5]], 'f4')
pos = np.zeros((N, 4, 3), 'f4'); pos[:] = s[:, None, :3] * 4 - 2; pos[:, :, :2] += q * .1; uv = np.broadcast_to(q + .5, (N, 4, 2)); u1 = np.broadcast_to(s[:, None, :2], (N, 4, 2)); u2 = np.broadcast_to(s[:, None, 2:], (N, 4, 2)); nr = np.zeros((N, 4, 3), 'f4'); nr[..., 1] = 1
ix = (np.arange(N)[:, None] * 4 + np.array([0, 1, 2, 0, 2, 3])).astype('u4'); parts = [(pos, 'VEC3', 5126), (nr, 'VEC3', 5126), (uv, 'VEC2', 5126), (u1, 'VEC2', 5126), (u2, 'VEC2', 5126), (ix, 'SCALAR', 5125)]; b = b''; bv = []; ac = []
for i, (a, t, c) in enumerate(parts):
    x = np.ascontiguousarray(a).tobytes(); bv.append(dict(buffer=0, byteOffset=len(b), byteLength=len(x))); e = dict(bufferView=i, componentType=c, type=t, count=N * (6 if i == 5 else 4)); b += x
    if i == 0: e.update(min=pos.reshape(-1, 3).min(0).tolist(), max=pos.reshape(-1, 3).max(0).tolist())
    ac.append(e)
write(O + 'raindrops.glb', dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=[0])], nodes=[dict(mesh=0, name='raindrops')], meshes=[dict(name='raindrops', primitives=[dict(attributes=dict(POSITION=0, NORMAL=1, TEXCOORD_0=2, TEXCOORD_1=3, TEXCOORD_2=4), indices=5, material=0)])], materials=[dict(name='rain')], accessors=ac, bufferViews=bv, buffers=[dict(byteLength=len(b))]), b)
print(os.listdir(O))
