"""Wall on both sides of the roll-up door between the subway and the passage from the garage: the hole in the tunnel wall is 3.4 m wide, the door 2.4. Makes C_E0001 (.cache/import/Tunneldoor.glb) and hangs it in the set 'up_tunnel'. Twice does no harm. With 'full' behind it: C_E0002 for the set 'plug'."""
import json, struct, numpy as np
import sys
FULL = len(sys.argv) > 1 # C_E0002, in the set 'plug': the whole hole walled up, as long as nobody has dug the passage
NAME, FILE, SET = ('C_E0002', 'Tunnelplug', 'plug') if FULL else ('C_E0001', 'Tunneldoor', 'up_tunnel')
D = np.array([-45., -10.4, 43.62]); B = [((-1.70, -.02, -.16), (1.70, 2.42, 0.)), ((-1.95, -.10, -.05), (1.95, 2.70, .40))] if FULL else []
for s in () if FULL else (-1, 1):
    for x0, x1, y0, y1, z0, z1 in ((1.205, 1.70, -.02, 2.42, -.16, 0.), (1.205, 1.95, -.10, 2.70, -.05, .40)): # flush with the frame; and behind it, past the edge of the hole
        a, b = sorted((s * x0, s * x1)); B.append(((a, y0, z0), (b, y1, z1)))
P, N, I = [], [], []
for lo, hi in B:
    lo, hi = np.array(lo), np.array(hi)
    for ax in range(3):
        u, w = (ax + 1) % 3, (ax + 2) % 3
        for g in (1, -1):
            q = []
            for a, b in ((0, 0), (1, 0), (1, 1), (0, 1)):
                v = np.zeros(3); v[ax] = (hi if g > 0 else lo)[ax]; v[u] = (lo, hi)[a][u]; v[w] = (lo, hi)[b][w]; q.append(v)
            if g < 0: q = [q[0], q[3], q[2], q[1]]
            n = np.zeros(3); n[ax] = g; k = len(P); P += q; N += [n] * 4; I += [k, k + 1, k + 2, k, k + 2, k + 3]
P, N = np.array(P, '<f4'), np.array(N, '<f4'); uv = np.where(abs(N[:, :1]) > .5, P[:, [2, 1]], np.where(abs(N[:, 1:2]) > .5, P[:, [0, 2]], P[:, [0, 1]])) / 2.4
buf = b''; view = []; acc = []
for a, ty, ct, tg in ((P, 'VEC3', 5126, 34962), (N, 'VEC3', 5126, 34962), (uv.astype('<f4'), 'VEC2', 5126, 34962), (np.ones((len(P), 4), '<f4'), 'VEC4', 5126, 34962), (np.array(I, '<u4'), 'SCALAR', 5125, 34963)):
    a = np.ascontiguousarray(a); view.append(dict(buffer=0, byteOffset=len(buf), byteLength=a.nbytes, target=tg)); buf += a.tobytes(); acc.append(dict(bufferView=len(view) - 1, componentType=ct, count=len(a), type=ty))
acc[0].update(min=P.min(0).tolist(), max=P.max(0).tolist())
g = dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=[0])], nodes=[dict(name=NAME, mesh=0)], meshes=[dict(name=NAME, primitives=[dict(attributes=dict(POSITION=0, NORMAL=1, TEXCOORD_0=2, COLOR_0=3), indices=4, material=0)])], materials=[dict(name='mend')], accessors=acc, bufferViews=view, buffers=[dict(byteLength=len(buf))])
j = json.dumps(g).encode(); j += b' ' * (-len(j) % 4); open('.cache/import/%s.glb' % FILE, 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(buf)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(buf), b'BIN\0') + buf)
f = 'Content/Data/city.json'; C = json.loads(open(f, encoding='utf8').read()); S = C['sets'][SET]; one = [1., 0., 0., 0., 1., 0., 0., 0., 1.]
S['m'] = [m for m in S['m'] if m['n'] != NAME] + [dict(n=NAME, big=2.5, c=0, x=[*one, *D.tolist()], q=[])]
S['b'] = [b for b in S['b'] if not (len(b) == 15 and b[12:] in ([.5, 2.44, .5], [3.41, 2.44, .5]))] + ([[*one, D[0], D[1] + 1.2, D[2] + .1, 3.41, 2.44, .5]] if FULL else [[*one, D[0] + s * 1.455, D[1] + 1.2, D[2] + .1, .5, 2.44, .5] for s in (-1, 1)])
open(f, 'w', encoding='utf8', newline='').write(json.dumps(C, separators=(',', ':'))); print(len(P), 'points', len(S['m']), 'meshes', len(S['b']), 'boxes')
