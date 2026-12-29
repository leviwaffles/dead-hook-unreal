"""Cuts the side door into the bus: right-hand wall, between the seat and the cage. The piece cut out is the door itself, so paint, window, lining and armour match.
Reads .cache/import/cars/basebus.glb (keeps an uncut copy) and the bus sets of Deep_0.glb; writes basebus.glb and .cache/import/Busdoor.glb."""
import json, struct, os, shutil, sys, numpy as np
sys.path.insert(0, 'Tools'); T = {5126: 'f4', 5125: 'u4', 5123: 'u2', 5121: 'u1'}; N = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}
X0, Y0, Y1, Z0, Z1 = 1.0, .49, 2.45, 1.10, 2.00  # what the hole is, in metres of the bus: x right, y up, nose to -z
def load(f):
    d = open(f, 'rb').read(); n = struct.unpack('<I', d[12:16])[0]; return json.loads(d[20:20 + n]), d[28 + n:]
def acc(g, b, i):
    a = g['accessors'][i]; v = g['bufferViews'][a['bufferView']]; o = v.get('byteOffset', 0) + a.get('byteOffset', 0); c = N[a['type']]; t = np.dtype(T[a['componentType']]); s = v.get('byteStride', 0)
    r = np.array([np.frombuffer(b, t, c, o + k * s) for k in range(a['count'])]) if s and s != c * t.itemsize else np.frombuffer(b, t, a['count'] * c, o).reshape(-1, c)
    return r.astype('f4') / (255. if t == 'u1' else 65535. if t == 'u2' else 1.) if a.get('normalized') else r
def split(P, ax, v):  # a polygon, on either side of a plane
    lo, hi = [], []
    for i in range(len(P)):
        a, c = P[i], P[(i + 1) % len(P)]; da, dc = a[ax] - v, c[ax] - v
        if da <= 0: lo.append(a)
        if da >= 0: hi.append(a)
        if da * dc < 0: m = a + (c - a) * (da / (da - dc)); lo.append(m); hi.append(m)
    return lo if len(lo) > 2 else [], hi if len(hi) > 2 else []
def cut(V):  # V: triangles x 3 x all their numbers, place first
    lo, hi = V[:, :, :3].min(1), V[:, :, :3].max(1); k = (hi[:, 0] > X0) & (hi[:, 1] > Y0) & (lo[:, 1] < Y1) & (hi[:, 2] > Z0) & (lo[:, 2] < Z1); out, in_ = [V[~k]], []; keep = []
    for t in V[k]:
        P = list(t)
        for ax, v, up in ((0, X0, 1), (1, Y0, 1), (1, Y1, 0), (2, Z0, 1), (2, Z1, 0)):
            l, h = split(P, ax, v); inn, o = (h, l) if up else (l, h)
            if o: keep += [np.array([o[0], o[i], o[i + 1]]) for i in range(1, len(o) - 1)]
            P = inn
            if not P: break
        if P: in_ += [np.array([P[0], P[i], P[i + 1]]) for i in range(1, len(P) - 1)]
    if keep: out.append(np.array(keep, 'f4'))
    return np.concatenate(out), np.array(in_, 'f4').reshape(-1, 3, V.shape[2])
def box(a, z):  # twelve triangles: place, normal, uv, colour
    a, z = np.array(a, 'f4'), np.array(z, 'f4'); R = []
    for ax in range(3):
        u, w = (ax + 1) % 3, (ax + 2) % 3
        for s in (0, 1):
            q = []
            for i, j in ((0, 0), (1, 0), (1, 1), (0, 1)):
                p = np.zeros(3, 'f4'); p[ax] = (a, z)[s][ax]; p[u] = (a, z)[i][u]; p[w] = (a, z)[j][w]; n = np.zeros(3, 'f4'); n[ax] = 1 if s else -1; q.append(np.concatenate([p, n, [p[u], p[w]], [1, 1, 1, 1]]))
            q = q if s else q[::-1]; R += [[q[0], q[1], q[2]], [q[0], q[2], q[3]]]
    return np.array(R, 'f4')
class Out:
    def __init__(s, g, b): s.g, s.b = g, b
    def add(s, A, ct, ty, target=None):
        s.b += b'\0' * (-len(s.b) % 4); r = A.tobytes(); v = dict(buffer=0, byteOffset=len(s.b), byteLength=len(r)); s.b += r; s.g['bufferViews'].append(v); a = dict(bufferView=len(s.g['bufferViews']) - 1, componentType=ct, type=ty, count=len(A.reshape(-1, N[ty])))
        if ty == 'VEC3': a['min'] = [float(x) for x in A.reshape(-1, 3).min(0)]; a['max'] = [float(x) for x in A.reshape(-1, 3).max(0)]
        s.g['accessors'].append(a); return len(s.g['accessors']) - 1
    def prim(s, V, m):
        W, I = np.unique(V.reshape(-1, V.shape[2]), axis=0, return_inverse=True); W = np.ascontiguousarray(W.astype('f4')); n = W[:, 3:6]; n = n / np.maximum(1e-6, np.linalg.norm(n, axis=1, keepdims=True)); at = dict(POSITION=s.add(W[:, :3].copy(), 5126, 'VEC3'), NORMAL=s.add(n.copy(), 5126, 'VEC3'), TEXCOORD_0=s.add(W[:, 6:8].copy(), 5126, 'VEC2'))
        if W.shape[1] > 8: at['COLOR_0'] = s.add(W[:, 8:12].copy(), 5126, 'VEC4')
        return dict(attributes=at, indices=s.add(I.reshape(-1).astype('u4'), 5125, 'SCALAR'), material=m)
    def save(s, f):
        s.g['buffers'] = [dict(byteLength=len(s.b))]; j = json.dumps(s.g).encode(); j += b' ' * (-len(j) % 4); b = s.b + b'\0' * (-len(s.b) % 4); open(f, 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(b)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(b), b'BIN\0') + b)
def tris(g, b, p):
    A = p['attributes']; V = [acc(g, b, A[k]) for k in ('POSITION', 'NORMAL', 'TEXCOORD_0')]; V.append(acc(g, b, A['COLOR_0']) if 'COLOR_0' in A else np.ones((len(V[0]), 4), 'f4')); V[3] = np.concatenate([V[3], np.ones((len(V[3]), 4 - V[3].shape[1]), 'f4')], 1); return np.concatenate(V, 1).astype('f4')[acc(g, b, p['indices']).reshape(-1).astype(int)].reshape(-1, 3, 12)
C = '.cache/import/cars/'; U = '.cache/import/basebus_uncut.glb'
if not os.path.exists(U): shutil.copy(C + 'basebus.glb', U)
g, b = load(U); o = Out(g, b); mat = {m['name']: i for i, m in enumerate(g['materials'])}; leaf = []
for x in g['nodes']:
    if x['name'] != 'basebus_body': continue
    M = g['meshes'][x['mesh']]; new = []
    for p in M['primitives']:
        n = g['materials'][p['material']]['name']; V = tris(g, b, p)
        if n in ('under', 'carpet', 'steel', 'seat', 'dash') and not (n == 'dash'): new.append(p); continue
        A, B = cut(V)
        if not len(B): new.append(p); continue
        new.append(o.prim(A, p['material'])); leaf.append(o.prim(B, p['material'])); print(n, len(V), '->', len(A), len(B))
    J = np.concatenate([box((1.09, Y0 - .03, Z0 - .035), (1.262, Y1 + .035, Z0)), box((1.09, Y0 - .03, Z1), (1.262, Y1 + .035, Z1 + .035)), box((1.09, Y1, Z0), (1.262, Y1 + .035, Z1)), box((1.09, Y0 - .03, Z0), (1.262, Y0, Z1))]); new.append(o.prim(J, mat['trim'])); M['primitives'] = new
e = .012; L = np.concatenate([box((1.115, Y0 + e, Z0 + e), (1.235, Y1 - e, Z0 + .045)), box((1.115, Y0 + e, Z1 - .045), (1.235, Y1 - e, Z1 - e)), box((1.115, Y1 - .05, Z0 + .045), (1.235, Y1 - e, Z1 - .045)), box((1.115, Y0 + e, Z0 + .045), (1.235, Y0 + .05, Z1 - .045))]); leaf.append(o.prim(L, mat['trim'])); K = np.concatenate([box((1.27, 1.12, Z0 + .10), (1.30, 1.15, Z0 + .28)), box((1.24, 1.12, Z0 + .10), (1.28, 1.15, Z0 + .13)), box((1.24, 1.12, Z0 + .25), (1.28, 1.15, Z0 + .28)), box((1.06, 1.12, Z0 + .10), (1.09, 1.15, Z0 + .28)), box((1.08, 1.12, Z0 + .10), (1.13, 1.15, Z0 + .13)), box((1.08, 1.12, Z0 + .25), (1.13, 1.15, Z0 + .28))]); leaf.append(o.prim(K, mat['chrome']))
S = [box((1.20, .305, Z0 + .03), (1.48, .335, Z1 - .03)), box((1.46, .145, Z0 + .03), (1.76, .175, Z1 - .03))]
R = [box((1.10, .30, z), (1.48, .34, z + .03)) for z in (Z0 + .0, Z1 - .03)] + [box((1.44, .14, z), (1.76, .18, z + .03)) for z in (Z0, Z1 - .03)] + [box((1.44, .14, z), (1.48, .34, z + .03)) for z in (Z0, Z1 - .03)]
edge = [box((1.465, .336, Z0 + .03), (1.482, .340, Z1 - .03)), box((1.745, .176, Z0 + .03), (1.762, .180, Z1 - .03))]
g['meshes'] += [dict(name='basebus_door', primitives=leaf), dict(name='basebus_steps', primitives=[o.prim(np.concatenate(S + R), mat['steel']), o.prim(np.concatenate(edge), mat['reflector'])])]
for n in ('door', 'steps'): g['nodes'].append(dict(name='basebus_' + n, mesh=len(g['meshes']) - (2 if n == 'door' else 1))); [s['nodes'].append(len(g['nodes']) - 1) for s in g['scenes']]
o.save(C + 'basebus.glb')
# the same through what hangs in and on it
g, b = load('.cache/import/Deep_0.glb'); q = dict(asset=g['asset'], scene=0, scenes=[dict(nodes=[])], nodes=[], meshes=[], materials=g['materials'], accessors=[], bufferViews=[]); o = Out(q, b'')
for old, piece in (('C_D0014', 'C_D8014'), ('C_D0001', 'C_D8001'), ('C_D0011', '')):
    m = next(m for m in g['meshes'] if m['name'] == old); A, B = [], []
    for p in m['primitives']:
        V = tris(g, b, p)
        if not piece: V = V.copy(); V[:, :, 2] -= 1.2; A.append(o.prim(V, p['material'])); continue
        a, c = cut(V); A.append(o.prim(a, p['material'])) if len(a) else 0; B.append(o.prim(c, p['material'])) if len(c) else 0
    for n, P in ((old, A), (piece, B)):
        if n and P: q['meshes'].append(dict(name=n, primitives=P)); q['nodes'].append(dict(name=n, mesh=len(q['meshes']) - 1)); q['scenes'][0]['nodes'].append(len(q['nodes']) - 1); print(n, len(P))
used = sorted({p['material'] for m in q['meshes'] for p in m['primitives']}); q['materials'] = [dict(name=g['materials'][i]['name']) for i in used]
for m in q['meshes']:
    for p in m['primitives']: p['material'] = used.index(p['material'])
o.save('.cache/import/Busdoor.glb')
