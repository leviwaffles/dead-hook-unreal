"""The moving parts of the tow gear, after TowRig in the old game -> .cache/import/cars/rig.glb"""
import json, struct, numpy as np
from math import *
parts = {}
def add(p, mat, v, n, i): parts.setdefault(p, {}).setdefault(mat, []).append((np.array(v, 'f4'), np.array(n, 'f4'), np.array(i, 'u4')))
def box(p, mat, at, s, r=.012):
    r = min(r, min(s) * .3); c = np.array(at) + np.array(s) / 2; h = np.array(s) / 2; V, N, I = [], [], []
    def quad(q):
        q = np.array(q); n = np.cross(q[1] - q[0], q[2] - q[0]); n = n / (np.linalg.norm(n) + 1e-9)
        if n @ q.mean(0) < 0: q = q[::-1]; n = -n
        b = len(V); V.extend(q + c); N.extend([n] * len(q)); I.extend([b, b + 1, b + 2] + ([b, b + 2, b + 3] if len(q) == 4 else []))
    for a in range(3):
        u, w = (a + 1) % 3, (a + 2) % 3
        for s1 in (-1, 1):
            def pt(x, y, z): q = np.zeros(3); q[a], q[u], q[w] = x, y, z; return q
            quad([pt(s1 * h[a], x * (h[u] - r), y * (h[w] - r)) for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))])
            for s2 in (-1, 1): quad([pt(s1 * h[a], s2 * (h[u] - r), -(h[w] - r)), pt(s1 * h[a], s2 * (h[u] - r), h[w] - r), pt(s1 * (h[a] - r), s2 * h[u], h[w] - r), pt(s1 * (h[a] - r), s2 * h[u], -(h[w] - r))])
    for x in (-1, 1):
        for y in (-1, 1):
            for z in (-1, 1): quad([(x * h[0], y * (h[1] - r), z * (h[2] - r)), (x * (h[0] - r), y * h[1], z * (h[2] - r)), (x * (h[0] - r), y * (h[1] - r), z * h[2])])
    add(p, mat, V, N, I)
def tube(p, mat, pts, r, k=10):
    pts = [np.array(q, float) for q in pts]; V, N, I = [], [], []; u = None
    for j, q in enumerate(pts):
        d = pts[min(j + 1, len(pts) - 1)] - pts[max(j - 1, 0)]; d /= np.linalg.norm(d); u = np.cross(d, [1, 0, 0] if abs(d[0]) < .9 else [0, 0, 1]) if u is None else u - d * (u @ d); u /= np.linalg.norm(u); w = np.cross(d, u)
        for a in range(k): t = a / k * 2 * pi; n = u * cos(t) + w * sin(t); V.append(q + n * r); N.append(n)
        if j:
            for a in range(k): b = (a + 1) % k; o = (j - 1) * k; I += [o + a, o + b, o + k + a, o + b, o + k + b, o + k + a]
    for j, s in ((0, -1), (len(pts) - 1, 1)):
        b = len(V); d = (pts[1] - pts[0]) if j == 0 else (pts[-1] - pts[-2]); d = d / np.linalg.norm(d) * s; V.append(pts[j]); N.append(d)
        for a in range(k): V.append(V[j * k + a]); N.append(d)
        for a in range(k): I += [b, b + 1 + (a + (s < 0)) % k, b + 1 + (a + (s > 0)) % k]
    add(p, mat, V, N, I)
for x in (-.15, .15): box('slide', 'steel', (x - .035, .22, .03), (.07, .86, .09))
box('slide', 'steel', (-.2, 1.04, .02), (.4, .07, .12)); box('slide', 'steel', (-.2, .19, .02), (.4, .07, .12)); tube('slide', 'chrome', [(0, .25, .07), (0, 1.05, .07)], .024)
box('carriage', 'stripe', (-.21, -.12, -.05), (.42, .26, .12), .02); box('carriage', 'steel', (-.1, -.07, .02), (.2, .15, .34), .015)
box('arm', 'steel', (-.065, -.05, 0), (.13, .1, 1)); box('head', 'stripe', (-.72, -.055, -.06), (1.44, .11, .12), .018); tube('head', 'steel', [(0, .05, -.02), (0, .115, -.02)], .07, 14)
for p, s in (('sidel', -1), ('sider', 1)): box(p, 'steel', (-.68 if s > 0 else 0, -.035, -.04), (.68, .07, .08)); box(p, 'stripe', (-.045, -.05, -.07), (.09, .1, .74), .018); tube(p, 'steel', [(0, .045, .62), (0, .1, .62)], .04, 12)
box('finger', 'steel', (-.045, -.045, 0), (.09, .09, .32), .02); box('hook', 'yellow', (-.055, .02, -.035), (.11, .17, .07), .02); tube('hook', 'steel', [(0, .05, -.045), (0, .05, .045)], .02)
tube('hook', 'steel', [(0, .04, 0), (0, -.02, 0)] + [(0, -.105 - sin(a) * .065, cos(a) * .065) for a in [-.5 * pi + .6 + i / 11 * pi * 1.35 for i in range(12)]], .018, 8); tube('cable', 'steel', [(0, 0, 0), (0, 1, 0)], .011, 6)
b = bytearray(); bv = []; ac = []; ms = []; mt = ['steel', 'stripe', 'chrome', 'yellow']
def put(a, t, c, mm=False):
    x = a.tobytes(); bv.append(dict(buffer=0, byteOffset=len(b), byteLength=len(x))); e = dict(bufferView=len(bv) - 1, componentType=c, type=t, count=a.size if t == 'SCALAR' else len(a))
    if mm: e.update(min=a.min(0).tolist(), max=a.max(0).tolist())
    ac.append(e); b.extend(x); return len(ac) - 1
for p, q in parts.items():
    pr = []
    for m, L in q.items():
        o = 0; ix = []
        for v, n, i in L: ix.append(i + o); o += len(v)
        v = np.concatenate([x[0] for x in L]); n = np.concatenate([x[1] for x in L]); pr.append(dict(attributes=dict(POSITION=put(v, 'VEC3', 5126, True), NORMAL=put(n.astype('f4'), 'VEC3', 5126), TEXCOORD_0=put(v[:, :2].copy(), 'VEC2', 5126)), indices=put(np.concatenate(ix).astype('u4'), 'SCALAR', 5125), material=mt.index(m)))
    ms.append(dict(name='rig_' + p, primitives=pr))
g = dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=list(range(len(ms))))], nodes=[dict(mesh=i, name=m['name']) for i, m in enumerate(ms)], meshes=ms, materials=[dict(name=m) for m in mt], accessors=ac, bufferViews=bv, buffers=[dict(byteLength=len(b))])
j = json.dumps(g).encode(); j += b' ' * (-len(j) % 4); b += b'\0' * (-len(b) % 4); open('.cache/import/cars/rig.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(b)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(b), b'BIN\0') + b); print(list(parts))
