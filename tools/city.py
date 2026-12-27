"""The exported city (.cache/city) -> City_N.glb files with every mesh once, textures, city_mats.json for the editor, and Content/Data/city.json + story.json for the game."""
import json, os, struct, re, collections, hashlib, glob
import numpy as np
from PIL import Image
SRC = '.cache/city'; OUT = '.cache/import'; OLD = '../DeadHook/'; CELL = 22.
S = json.load(open(SRC + '/scene.json', encoding='utf8')); G = np.memmap(SRC + '/geo.bin', np.uint8, 'r'); M = S['materials']; os.makedirs('Content/Data', exist_ok=True)
for f in glob.glob(OUT + '/City_*.glb'): os.remove(f)
def arr(off, n, k, t=np.float32): return np.frombuffer(G[off:off + n * k * 4].tobytes(), t).reshape(-1, k)
def surf(s):
    v = arr(s['v'], s['n'], 3); n = arr(s['nrm'], s['n'], 3) if 'nrm' in s else np.tile([0, 1, 0], (s['n'], 1)).astype('f4')
    uv = arr(s['uv'], s['n'], 2) if 'uv' in s else np.zeros((s['n'], 2), 'f4'); c = arr(s['col'], s['n'], 4) if 'col' in s else np.ones((s['n'], 4), 'f4')
    return v, n, uv, c, (arr(s['i'], s['ni'], 1, np.int32).ravel() if 'i' in s else np.arange(s['n'], dtype='i4')).reshape(-1, 3)
# equal materials are one
same = {}; to = {-1: -1}
lampy = lambda m: m['shader'] == 'standard' and m['params'].get('emit') and abs(max(m['params']['albedo'][:3]) - .12) < .001
for i, m in enumerate(M): k = (str(i) if lampy(m) else '') + json.dumps({a: b for a, b in m.items() if a != 'name'}, sort_keys=True); to[i] = same.setdefault(k, i)
# the traffic lights keep their six
used = set(); files = []; cur = None
def fresh(): return dict(blob=bytearray(), J={'asset': {'version': '2.0'}, 'buffers': [], 'bufferViews': [], 'accessors': [], 'meshes': [], 'nodes': [], 'materials': [], 'scenes': [{'nodes': []}], 'scene': 0}, mats={})
def flush():
    global cur
    if not cur or not cur['J']['meshes']: return
    J, blob = cur['J'], cur['blob']; blob.extend(b'\0' * (-len(blob) % 4)); J['buffers'] = [{'byteLength': len(blob)}]; js = json.dumps(J).encode(); js += b' ' * (-len(js) % 4); f = OUT + '/City_%d.glb' % len(files); files.append(f)
    open(f, 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(js) + len(blob)) + struct.pack('<I4s', len(js), b'JSON') + js + struct.pack('<I4s', len(blob), b'BIN\0') + bytes(blob)); cur = None
def acc(a, typ, ct, target, mm=False):
    J, blob = cur['J'], cur['blob']; blob.extend(b'\0' * (-len(blob) % 4)); b = a.tobytes(); J['bufferViews'].append({'buffer': 0, 'byteOffset': len(blob), 'byteLength': len(b), 'target': target}); blob.extend(b)
    d = {'bufferView': len(J['bufferViews']) - 1, 'componentType': ct, 'count': len(a), 'type': typ}
    if mm: d['min'] = a.min(0).tolist(); d['max'] = a.max(0).tolist()
    J['accessors'].append(d); return len(J['accessors']) - 1
size = {}; made = {}
def add(parts):
    global cur
    h = hashlib.md5()
    for m, v, n, uv, c, i in parts: h.update(str(m).encode()); h.update(np.round(v, 3).tobytes()); h.update(i.tobytes())
    h = h.hexdigest()
    if h in made: return made[h]
    if cur and len(cur['blob']) > 45e6: flush()
    if cur is None: cur = fresh()
    name = made[h] = 'C_%04d' % len(made); P = []; J = cur['J']; lo = np.min([p[1].min(0) for p in parts], 0); hi = np.max([p[1].max(0) for p in parts], 0); size[name] = float(np.linalg.norm(hi - lo))
    for m, v, n, uv, c, i in parts:
        used.add(m)
        if m not in cur['mats']: cur['mats'][m] = len(cur['mats']); J['materials'].append({'name': 'M%d' % m if m >= 0 else 'Mnone', 'doubleSided': True})
        P.append({'attributes': {'POSITION': acc(v.astype('<f4'), 'VEC3', 5126, 34962, True), 'NORMAL': acc(n.astype('<f4'), 'VEC3', 5126, 34962), 'TEXCOORD_0': acc(uv.astype('<f4'), 'VEC2', 5126, 34962), 'COLOR_0': acc(np.clip(c, 0, 1).astype('<f4'), 'VEC4', 5126, 34962)}, 'indices': acc(i[:, [0, 2, 1]].astype('<u4').ravel(), 'SCALAR', 5125, 34963), 'material': cur['mats'][m]})
    J['meshes'].append({'name': name, 'primitives': P}); J['nodes'].append({'name': name, 'mesh': len(J['meshes']) - 1}); J['scenes'][0]['nodes'].append(len(J['nodes']) - 1); return name
def mats(mi, over, all_): return [to[all_ if all_ >= 0 else over[k] if k < len(over) and over[k] >= 0 else s['mat']] for k, s in enumerate(S['meshes'][mi]['surfaces'])]
memo = {}
def meshes(mi, over=(), all_=-1, whole=False):
    mm = tuple(mats(mi, over, all_)); key = (mi, mm, whole)
    if key in memo: return memo[key]
    P = [(m,) + surf(s) for m, s in zip(mm, S['meshes'][mi]['surfaces'])]; P = [p for p in P if len(p[5])]
    if not P: memo[key] = []; return []
    ext = max(np.ptp(np.concatenate([p[1] for p in P]), axis=0)[[0, 2]])
    if whole or ext < 34: out = [add(P)]
    else:
        cells = collections.defaultdict(list)
        for m, v, n, uv, c, t in P:
            k = np.floor(v[t].mean(1)[:, [0, 2]] / CELL).astype(int); u, inv = np.unique(k, axis=0, return_inverse=True); inv = inv.ravel()
            for j in range(len(u)): tt = t[inv == j]; ids, r = np.unique(tt, return_inverse=True); cells[tuple(u[j])].append((m, v[ids], n[ids], uv[ids], c[ids], r.reshape(-1, 3).astype('i4')))
        out = [add(p) for p in cells.values()]
    memo[key] = out; return out
R = lambda a, n=4: [round(float(x), n) for x in a]
tex = {}
def want(p):
    if not p or not p.startswith('res://') or '::' in p: return ''
    if p in tex: return tex[p]
    f = OLD + p.replace('res://', ''); n = 'T_' + re.sub(r'[^A-Za-z0-9_]', '_', os.path.splitext(os.path.basename(f))[0]); tex[p] = n
    if os.path.exists(f) and not os.path.exists(OUT + '/tex/%s.png' % n): im = Image.open(f); im = im.convert('RGBA' if 'A' in im.getbands() else 'RGB'); im.save(OUT + '/tex/%s.png' % n, compress_level=1)
    elif not os.path.exists(f): print('missing', f)
    return n
sets = {}
for name, q in S['sets'].items():
    by = collections.defaultdict(list)
    for e in q['instances']:
        ms = S['meshes'][e['mesh']]['surfaces']
        if not ms or any(s['mat'] >= 0 and M[s['mat']]['shader'] in ('skyline.gdshader', 'GPUParticles') for s in ms): continue
        for n in meshes(e['mesh'], e['over'], e['all'], name.startswith(('door', 'train', 'lift', 'fur'))): by[(n, 0)].append((e['xf'], []))
    for e in q['multi']:
        if S['meshes'][e['mesh']]['surfaces']:
            for n in meshes(e['mesh'], (), e['all'], True):
                for r in e['rows']: by[(n, 1)].append((r['xf'], r.get('custom') or []))
    d = {'m': [], 'l': [], 'd': [], 't': [], 'b': [R(b, 3) for b in q['boxes']], 'p': [R(p) for p in q['parking']]}
    for (n, k), rows in by.items(): c = len(rows[0][1]); d['m'].append({'n': n, 'big': round(size[n], 1), 'c': c, 'x': [y for r in rows for y in R(r[0])], 'q': [y for r in rows for y in R(r[1])]})
    for l in q['lights']: d['l'].append({'s': int(l['type'] == 'SpotLight3D'), 'x': R(l['xf']), 'c': R(l['color'][:3]), 'e': round(l['energy'], 3), 'r': round(l['range'], 2), 'a': round(l.get('angle', 0), 1), 'h': int(l['shadow'])})
    for l in q['decals']:
        if l['tex'] and want(l['tex']['tex']): d['d'].append({'x': R(l['xf']), 's': R(l['size']), 'n': want(l['tex']['tex']), 'o': R(l['mod'])})
    for l in q['labels']: d['t'].append({'x': R(l['xf']), 't': l['text'], 'h': round(l['size'] * l['px'], 3), 'c': R(l['color'])})
    sets[name] = d
flush()
def scan(o):
    if isinstance(o, dict):
        if set(o) == {'tex'}: o['tex'] = want(o['tex'])
        else: [scan(v) for v in o.values()]
    elif isinstance(o, list): [scan(v) for v in o]
keep = {str(k): M[k] for k in used if k >= 0}; scan(keep)
if not os.path.exists(OUT + '/tex/T_chainlink.png'): # as Place._wire draws it
    y, x = np.mgrid[0:128, 0:128]; a = np.minimum(np.abs((x + y) % 32 - 16.), np.abs((x - y) % 32 - 16.)); im = np.zeros((128, 128, 4), 'u1'); im[..., :3] = (158, 163, 168); im[..., 3] = np.clip(2.6 - a, 0, 1) * 255; Image.fromarray(im).save(OUT + '/tex/T_chainlink.png')
for m in keep.values():
    p = m.get('params', {})
    if m['shader'] == 'standard' and p.get('t_c') == {'tex': ''} and p.get('alpha') == 1 and p.get('cull') == 2: p['t_c'] = {'tex': 'T_chainlink'}; p['alpha'] = 2
dec = sorted({x['n'] for s in sets.values() for x in s['d']})
sig = [k for k, m in keep.items() if m['shader'] == 'standard' and m['params'].get('emit') and abs(max(m['params']['albedo'][:3]) - .12) < .001]
json.dump({'materials': keep, 'decals': dec}, open(OUT + '/city_mats.json', 'w'))
json.dump({'sets': sets, 'doors': S['doors'], 'lamps': ['K%s' % k for k in sorted(sig, key=int)]}, open('Content/Data/city.json', 'w'), separators=(',', ':'))
D = json.load(open(SRC + '/data.json', encoding='utf8')); json.dump(D, open('Content/Data/story.json', 'w', encoding='utf8', newline='\n'), separators=(',', ':'), ensure_ascii=False)
print('meshes', len(made), 'files', len(files), 'MB', sum(os.path.getsize(f) for f in files) >> 20, 'materials', len(keep), 'shaders', collections.Counter(m['shader'] for m in keep.values()), 'signals', sig, 'textures', len(tex), 'decals', len(dec), 'json MB', round(os.path.getsize('Content/Data/city.json') / 1e6, 1), 'story', os.path.getsize('Content/Data/story.json'))
for m in keep.values():
    if m['shader'] not in ('surface.gdshader', 'standard', 'ground.gdshader', 'window.gdshader'): print(json.dumps(m)[:300])
