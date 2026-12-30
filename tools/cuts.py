"""Doors and lids of the cars as pieces of their own, and the body without them: .cache/import/cuts/<car>.glb. The pieces are marked in the colour of the points (red * 12.75 = the tag in cars.json)."""
import json, struct, numpy as np
C = json.load(open('Content/Data/cars.json')); I = '.cache/import/'; T = {5126: '<f4', 5125: '<u4', 5123: '<u2', 5121: 'u1'}; W = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}; done = 0
for k, v in C.items():
    if not v.get('parts'): continue
    b = open(I + 'cars/%s.glb' % k, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; j = json.loads(b[20:20 + n]); O = 28 + n
    def acc(i):
        a = j['accessors'][i]; w = j['bufferViews'][a['bufferView']]; c = W[a['type']]; return np.frombuffer(b, T[a['componentType']], a['count'] * c, O + w.get('byteOffset', 0) + a.get('byteOffset', 0)).reshape(-1, c)
    body = next(m for m in j['meshes'] if m['name'] == k + '_body'); buf = []; at = 0; views = []; accs = []; made = {}
    def put(a, ty, ct, tg, lim=False):
        global at
        a = np.ascontiguousarray(a); s = a.tobytes(); s += b'\0' * (-len(s) % 4); views.append(dict(buffer=0, byteOffset=at, byteLength=len(s), target=tg)); at += len(s); buf.append(s); e = dict(bufferView=len(views) - 1, componentType=ct, type=ty, count=len(a))
        if lim: e.update(min=a.min(0).tolist(), max=a.max(0).tolist())
        accs.append(e); return len(accs) - 1
    for p in body['primitives']:
        q = p['attributes']; P, N, U, K = (acc(q[x]) for x in ('POSITION', 'NORMAL', 'TEXCOORD_0', 'COLOR_0')); ix = acc(p['indices']).ravel().reshape(-1, 3); tag = np.round(K[:, 0] / 255 * 12.75).astype(int)[ix[:, 0]]
        for t in np.unique(tag):
            f = ix[tag == t]; u, r = np.unique(f, return_inverse=True); r = r.reshape(-1).astype('<u4')
            made.setdefault(int(t), []).append(dict(attributes=dict(POSITION=put(P[u].astype('<f4'), 'VEC3', 5126, 34962, True), NORMAL=put(N[u].astype('<f4'), 'VEC3', 5126, 34962), TEXCOORD_0=put(U[u].astype('<f4'), 'VEC2', 5126, 34962), COLOR_0=put(np.broadcast_to(np.array([0, 0, 0, 1], '<f4'), (len(u), 4)), 'VEC4', 5126, 34962)), indices=put(r, 'SCALAR', 5125, 34963), material=p['material']))
    want = [0] + [int(p['tag']) for p in v['parts']]; assert all(t in made for t in want), (k, want, list(made))
    ms = [dict(name='%s_%s' % (k, 'shell' if t == 0 else 'part%d' % t), primitives=made[t]) for t in want]
    g = dict(asset=dict(version='2.0'), scene=0, scenes=[dict(nodes=list(range(len(ms))))], nodes=[dict(name=m['name'], mesh=i) for i, m in enumerate(ms)], meshes=ms, materials=[dict(name=m['name']) for m in j['materials']], accessors=accs, bufferViews=views, buffers=[dict(byteLength=at)])
    s = json.dumps(g).encode(); s += b' ' * (-len(s) % 4); B = b''.join(buf); open(I + 'cuts/%s.glb' % k, 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(s) + len(B)) + struct.pack('<I4s', len(s), b'JSON') + s + struct.pack('<I4s', len(B), b'BIN\0') + B); done += len(ms)
print(done, 'pieces')
