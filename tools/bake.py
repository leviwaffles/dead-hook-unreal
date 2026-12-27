"""Exported street (geo.bin + scene.json) -> one .glb with split-up meshes, textures as .png, and place.json for the editor script."""
import json, os, sys, struct, re, collections
import numpy as np
from PIL import Image
SRC = '.cache/street'; OUT = '.cache/import'; OLD = '../DeadHook/'; CELL = 14.
os.makedirs(OUT + '/tex', exist_ok=True)
S = json.load(open(SRC + '/scene.json', encoding='utf8')); G = np.memmap(SRC + '/geo.bin', np.uint8, 'r')
def arr(off, n, k, t=np.float32): return np.frombuffer(G[off:off + n * k * 4].tobytes(), t).reshape(-1, k)
def surf(s):
    v = arr(s['v'], s['n'], 3); n = arr(s['nrm'], s['n'], 3) if 'nrm' in s else np.tile([0, 1, 0], (s['n'], 1)).astype('f4')
    uv = arr(s['uv'], s['n'], 2) if 'uv' in s else np.zeros((s['n'], 2), 'f4'); c = arr(s['col'], s['n'], 4) if 'col' in s else np.ones((s['n'], 4), 'f4')
    i = arr(s['i'], s['ni'], 1, np.int32).ravel() if 'i' in s else np.arange(s['n'], dtype='i4')
    return v, n, uv, c, i.reshape(-1, 3)
blob = bytearray(); J = {'asset': {'version': '2.0'}, 'buffers': [], 'bufferViews': [], 'accessors': [], 'meshes': [], 'nodes': [], 'materials': [], 'scenes': [{'nodes': []}], 'scene': 0}
def acc(a, typ, ct, target, mm=False):
    while len(blob) % 4: blob.append(0)
    b = a.tobytes(); J['bufferViews'].append({'buffer': 0, 'byteOffset': len(blob), 'byteLength': len(b), 'target': target}); blob.extend(b)
    d = {'bufferView': len(J['bufferViews']) - 1, 'componentType': ct, 'count': len(a), 'type': typ}
    if mm: d['min'] = a.min(0).tolist(); d['max'] = a.max(0).tolist()
    J['accessors'].append(d); return len(J['accessors']) - 1
used = {}
def mat(k):
    if k not in used: used[k] = len(used); J['materials'].append({'name': 'M%d' % k if k >= 0 else 'Mnone', 'doubleSided': True})
    return used[k]
def add(name, parts):
    P = []
    for m, v, n, uv, c, i in parts:
        # Godot winds clockwise, glTF counter-clockwise
        P.append({'attributes': {'POSITION': acc(v.astype('<f4'), 'VEC3', 5126, 34962, True), 'NORMAL': acc(n.astype('<f4'), 'VEC3', 5126, 34962), 'TEXCOORD_0': acc(uv.astype('<f4'), 'VEC2', 5126, 34962), 'COLOR_0': acc(np.clip(c, 0, 1).astype('<f4'), 'VEC4', 5126, 34962)},
                  'indices': acc(i[:, [0, 2, 1]].astype('<u4').ravel(), 'SCALAR', 5125, 34963), 'material': mat(m)})
    J['meshes'].append({'name': name, 'primitives': P}); J['nodes'].append({'name': name, 'mesh': len(J['meshes']) - 1}); J['scenes'][0]['nodes'].append(len(J['nodes']) - 1)
def split(mi, over):
    """A merged mesh in pieces of 14 m, so each piece gets its own distance field and culling."""
    cells = collections.defaultdict(list)
    for k, s in enumerate(S['meshes'][mi]['surfaces']):
        v, n, uv, c, t = surf(s); m = over[k] if k < len(over) and over[k] >= 0 else s['mat']
        ce = v[t].mean(1); key = np.floor(ce[:, [0, 2]] / CELL).astype(int); u, inv = np.unique(key, axis=0, return_inverse=True); inv = inv.ravel()
        for j in range(len(u)):
            tt = t[inv == j]; ids, re_ = np.unique(tt, return_inverse=True); cells[tuple(u[j])].append((m, v[ids], n[ids], uv[ids], c[ids], re_.reshape(-1, 3)))
    return cells
names = {}
def whole(mi, over=(), all_=-1):
    key = (mi, tuple(over), all_)
    if key not in names:
        names[key] = 'SM_%04d' % len(names); add(names[key], [(all_ if all_ >= 0 else (over[k] if k < len(over) and over[k] >= 0 else s['mat']),) + surf(s) for k, s in enumerate(S['meshes'][mi]['surfaces'])])
    return names[key]
place = {'static': [], 'multi': []}; cut = {}
tri = lambda mi: sum((s.get('ni') or s['n']) // 3 for s in S['meshes'][mi]['surfaces'])
for q in S['instances']:
    if not S['meshes'][q['mesh']]['surfaces']: continue
    if q['name'] == 'skyline' or any(S['materials'][s['mat']]['shader'] == 'skyline.gdshader' for s in S['meshes'][q['mesh']]['surfaces'] if s['mat'] >= 0): continue
    ext = max(np.ptp(np.concatenate([surf(s)[0] for s in S['meshes'][q['mesh']]['surfaces']]), axis=0)[[0, 2]])
    if ext > 30 and q['all'] < 0:
        key = (q['mesh'], tuple(q['over']))
        if key not in cut:
            cut[key] = []
            for c, parts in split(q['mesh'], q['over']).items(): n = 'SC_%02d_%s_%s' % (len(cut), str(c[0]).replace('-', 'm'), str(c[1]).replace('-', 'm')); add(n, parts); cut[key].append(n)
        for n in cut[key]: place['static'].append({'mesh': n, 'xf': q['xf'], 'tag': q['name']})
    else: place['static'].append({'mesh': whole(q['mesh'], q['over'], q['all']), 'xf': q['xf'], 'tag': q['name']})
for q in S['multi']:
  if S['meshes'][q['mesh']]['surfaces']: place['multi'].append({'mesh': whole(q['mesh'], (), q['all']), 'rows': q['rows']})
J['buffers'] = [{'byteLength': len(blob)}]; js = json.dumps(J).encode(); js += b' ' * (-len(js) % 4); blob.extend(b'\0' * (-len(blob) % 4))
open(OUT + '/Street.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(js) + len(blob)) + struct.pack('<I4s', len(js), b'JSON') + js + struct.pack('<I4s', len(blob), b'BIN\0') + bytes(blob))
# textures
tex = {}
def want(p):
    if not p or not p.startswith('res://') or '::' in p: return ''
    if p in tex: return tex[p]
    f = OLD + p.replace('res://', ''); n = 'T_' + re.sub(r'[^A-Za-z0-9_]', '_', os.path.splitext(os.path.basename(f))[0]); tex[p] = n
    if os.path.exists(f) and not os.path.exists(OUT + '/tex/%s.png' % n):
        im = Image.open(f); im = im.convert('RGBA' if 'A' in im.getbands() else 'RGB'); im.save(OUT + '/tex/%s.png' % n, compress_level=1)
    elif not os.path.exists(f): print('missing', f)
    return n
def scan(o):
    if isinstance(o, dict):
        if set(o) == {'tex'}: o['tex'] = want(o['tex'])
        else: [scan(v) for v in o.values()]
    elif isinstance(o, list): [scan(v) for v in o]
scan(S['materials']); scan(S['decals'])
place.update(materials={str(k): S['materials'][k] for k in used if k >= 0}, lights=S['lights'], decals=S['decals'], labels=S['labels'], parking=S['parking'])
json.dump(place, open(OUT + '/place.json', 'w'))
print('meshes', len(J['meshes']), 'materials', len(used), 'static', len(place['static']), 'multi rows', sum(len(m['rows']) for m in place['multi']), 'glb MB', len(blob) >> 20, 'textures', len(tex), sorted(set(Image.open(OUT + '/tex/' + n + '.png').size for n in tex.values() if os.path.exists(OUT + '/tex/' + n + '.png'))))
