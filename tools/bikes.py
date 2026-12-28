"""Motorcycles for the import: everything that never moves becomes one mesh (the parts sharing a material joined), the front end, wheels and stand stay apart.  Writes .cache/import/bikes/*.glb and adds them to Content/Data/cars.json"""
import json, struct, numpy as np, os, re
G = '../DeadHook/assets/cars/'; O = '.cache/import/bikes/'; os.makedirs(O, exist_ok=True); D = json.load(open(G + 'bikes.json')); STILL = ['body', 'tank', 'saddle', 'exhaust', 'fender_b', 'lamp', 'extra', 'fairing', 'engine']
CT = {5120: 'i1', 5121: 'u1', 5122: '<i2', 5123: '<u2', 5125: '<u4', 5126: '<f4'}; NC = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}
def load(f):
    d = open(f, 'rb').read(); n = struct.unpack('<I', d[12:16])[0]; return json.loads(d[20:20 + n]), d[28 + n:]
def arr(g, b, i):
    a = g['accessors'][i]; v = g['bufferViews'][a['bufferView']]; t = np.dtype(CT[a['componentType']]); c = NC[a['type']]; o = v.get('byteOffset', 0) + a.get('byteOffset', 0); st = v.get('byteStride', t.itemsize * c)
    x = np.lib.stride_tricks.as_strided(np.frombuffer(b, 'u1', offset=o)[:], (a['count'], t.itemsize * c), (st, 1)).copy() if a['count'] else np.zeros((0, t.itemsize * c), 'u1'); x = np.ascontiguousarray(x).view(t).reshape(a['count'], c)
    return x.astype('f4') / {'u1': 255., '<u2': 65535.}.get(CT[a['componentType']], 1.) if a.get('normalized') else x
class Out:
    def __init__(s): s.b = b''; s.bv = []; s.ac = []
    def add(s, x, kind, ct):
        x = np.ascontiguousarray(x); s.bv.append(dict(buffer=0, byteOffset=len(s.b), byteLength=x.nbytes)); a = dict(bufferView=len(s.bv) - 1, componentType=ct, type=kind, count=len(x))
        if kind == 'VEC3': a.update(min=[float(v) for v in x.min(0)], max=[float(v) for v in x.max(0)])
        s.b += x.tobytes(); s.b += b'\0' * (-len(s.b) % 4); s.ac.append(a); return len(s.ac) - 1
for k in D:
    g, b = load(G + k + '.glb'); nodes = {n['name']: n for n in g['nodes'] if 'mesh' in n}; o = Out(); meshes = []; keep = ['POSITION', 'NORMAL', 'TANGENT', 'TEXCOORD_0', 'TEXCOORD_1', 'COLOR_0']
    def join(names):
        by = {}
        for n in names:
            if n not in nodes: continue
            for p in g['meshes'][nodes[n]['mesh']]['primitives']: by.setdefault(p['material'], []).append(p)
        prims = []
        for m, ps in sorted(by.items()):
            have = [q for q in keep if all(q in p['attributes'] for p in ps)]; at = {q: np.concatenate([arr(g, b, p['attributes'][q]).astype('f4') for p in ps]) for q in have}; ix = []; n0 = 0
            for p in ps: c = g['accessors'][p['attributes']['POSITION']]['count']; ix.append((arr(g, b, p['indices']).astype('u4').ravel() if 'indices' in p else np.arange(c, dtype='u4')) + n0); n0 += c
            prims.append(dict(attributes={q: o.add(v, 'VEC%d' % v.shape[1], 5126) for q, v in at.items()}, indices=o.add(np.concatenate(ix).reshape(-1, 1), 'SCALAR', 5125), material=m))
        return prims
    for name, parts in [('body', STILL), ('steering', ['steering']), ('wheel', ['wheel']), ('wheel2', ['wheel2']), ('stand', ['stand'])]:
        p = join(parts)
        if p: meshes.append(dict(name=k + '_' + name, primitives=p))
    q = dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=list(range(len(meshes))))], nodes=[dict(name=m['name'], mesh=i) for i, m in enumerate(meshes)], meshes=meshes, materials=[dict(name=m['name']) for m in g['materials']], accessors=o.ac, bufferViews=o.bv, buffers=[dict(byteLength=len(o.b))])
    j = json.dumps(q).encode(); j += b' ' * (-len(j) % 4); open(O + k + '.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(o.b)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(o.b), b'BIN\0') + o.b); print(k, [(m['name'], len(m['primitives'])) for m in meshes])
spec = {}
for l in open('../DeadHook/scripts/cars/car_specs.gd', encoding='utf8'):
    m = re.match(r'\s*"(\w+)": (\{"name".*\}),?\s*$', l)
    if m: spec[m[1]] = json.loads(m[2])
P = {}
t = open('../DeadHook/scripts/cars/bike_spots.gd', encoding='utf8').read(); t = t[t.index('const PAINT'):]; t = t[:t.index('\nconst BAR')]
for k, l in re.findall(r'"(\w+)": \[(.*?)\](?=[,}])', t, re.S): P[k] = [[float(x) for x in c.split(',')] for c in re.findall(r'Color\(([^)]*)\)', l)]
C = json.load(open('Content/Data/cars.json')); C.update({k: {**D[k], 'spec': spec[k], 'paints': P[k]} for k in D}); json.dump(C, open('Content/Data/cars.json', 'w')); json.dump(C, open(O + 'cars.json', 'w')); print(len(C), {k: len(v) for k, v in P.items()})
