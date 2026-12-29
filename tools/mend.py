"""Concrete behind every slit in the walls below the street. tools/scan finds the slits; this makes the pieces (C_D9000..) and hangs them in the set 'tunnels'."""
import json, struct, pickle, numpy as np, collections
A = pickle.load(open('.cache/scan/plugs.pkl', 'rb')); F = [((1,0,0),(0,1,0),(0,0,1)),((0,1,0),(0,0,1),(1,0,0)),((0,0,1),(1,0,0),(0,1,0))]
cells = collections.defaultdict(list)
for s, L in A:
    S = {tuple(map(int, v)) for v in L}
    for v in S:
        for n, u, w in F:
            for g in (1, -1):
                if tuple(a + b * g for a, b in zip(v, n)) in S: continue
                n_, u_, w_ = np.array(n), np.array(u), np.array(w); o = np.array(v) + (n_ if g > 0 else 0); q = np.array([o, o + u_, o + u_ + w_, o + w_], float) * s
                if g < 0: q = q[[0, 3, 2, 1]]
                c = (v[0] * s // 60, v[2] * s // 60); cells[c].append((q, n_ * g))
buf = b''; acc = []; view = []; mesh = []; node = []; parts = []
def add(a, ty, ct, tgt, mm=False):
    global buf
    a = np.ascontiguousarray(a); view.append(dict(buffer=0, byteOffset=len(buf), byteLength=a.nbytes, target=tgt)); buf += a.tobytes() + b'\0' * (-a.nbytes % 4); d = dict(bufferView=len(view) - 1, componentType=ct, count=len(a), type=ty)
    if mm: d.update(min=a.min(0).tolist(), max=a.max(0).tolist())
    acc.append(d); return len(acc) - 1
for i, (c, Q) in enumerate(sorted(cells.items())):
    P = np.concatenate([q for q, _ in Q]); mid = ((P.min(0) + P.max(0)) / 2).round(2); N = np.repeat([n for _, n in Q], 4, 0).astype('<f4'); I = (np.arange(len(Q))[:, None] * 4 + np.array([0, 1, 2, 0, 2, 3])).ravel().astype('<u4')
    uv = np.where(abs(N[:, :1]) > .5, P[:, [2, 1]], np.where(abs(N[:, 1:2]) > .5, P[:, [0, 2]], P[:, [0, 1]])) / 2.4; name = 'C_D%d' % (9000 + i)
    mesh.append(dict(name=name, primitives=[dict(attributes=dict(POSITION=add((P - mid).astype('<f4'), 'VEC3', 5126, 34962, True), NORMAL=add(N, 'VEC3', 5126, 34962), TEXCOORD_0=add(uv.astype('<f4'), 'VEC2', 5126, 34962), COLOR_0=add(np.full((len(P), 4), [.62, .6, .58, 1.], '<f4'), 'VEC4', 5126, 34962)), indices=add(I, 'SCALAR', 5125, 34963), material=0)])); node.append(dict(name=name, mesh=i))
    parts.append(dict(n=name, big=round(float(np.linalg.norm(P.max(0) - P.min(0)) / 2), 1), c=0, x=[1., 0., 0., 0., 1., 0., 0., 0., 1., *map(float, mid)], q=[]))
g = dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=list(range(len(node))))], nodes=node, meshes=mesh, materials=[dict(name='mend')], accessors=acc, bufferViews=view, buffers=[dict(byteLength=len(buf))])
j = json.dumps(g).encode(); j += b' ' * (-len(j) % 4); open('.cache/import/Mend.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(buf)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(buf), b'BIN\0') + buf)
f = 'Content/Data/city.json'; t = open(f, encoding='utf8').read(); C = json.loads(t); T = C['sets']['tunnels']; T['m'] = [m for m in T['m'] if not m['n'].startswith('C_D9')] + parts; open(f, 'w', encoding='utf8', newline='').write(json.dumps(C, separators=(',', ':')))
print(len(parts), 'pieces', sum(len(q) for q in cells.values()) * 2, 'triangles', [p['big'] for p in parts], len(t))
