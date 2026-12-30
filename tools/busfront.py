"""Room to stand between the two front seats of the bus: both narrower, the passenger's against the wall. Runs after busdoor.py, on .cache/import/cars/basebus.glb; twice does no harm."""
import json, struct, numpy as np
F = '.cache/import/cars/basebus.glb'; b = bytearray(open(F, 'rb').read()); n = struct.unpack('<I', b[12:16])[0]; j = json.loads(bytes(b[20:20 + n])); O = 28 + n; done = 0
def at(i): a = j['accessors'][i]; v = j['bufferViews'][a['bufferView']]; assert not v.get('byteStride') or v['byteStride'] == 12; return np.frombuffer(b, '<f4', a['count'] * 3, O + v.get('byteOffset', 0) + a.get('byteOffset', 0)).reshape(-1, 3)
for x in j['nodes']:
    if x['name'] != 'basebus_body': continue
    for p in j['meshes'][x['mesh']]['primitives']:
        if j['materials'][p['material']]['name'] != 'seat': continue
        P, N = at(p['attributes']['POSITION']), at(p['attributes']['NORMAL'])
        for sd, to in ((-1, -.57), (1, .79)):
            k = (P[:, 2] < -3.4) & (P[:, 0] * sd > 0); lo, hi = P[k, 0].min(), P[k, 0].max()
            if hi - lo < .7: continue
            s = .56 / (hi - lo); P[k, 0] = to + (P[k, 0] - (lo + hi) / 2) * s; m = N[k]; m[:, 0] /= s; N[k] = m / np.linalg.norm(m, axis=1, keepdims=True); done += 1
        a = j['accessors'][p['attributes']['POSITION']]; q = P[P[:, 2] < -3.4]; print('seats', done, [(round(float(q[q[:, 0] * s > 0, 0].min()), 2), round(float(q[q[:, 0] * s > 0, 0].max()), 2)) for s in (-1, 1)])
open(F, 'wb').write(b)
