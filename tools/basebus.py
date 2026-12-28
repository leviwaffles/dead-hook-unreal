"""The bus Nick keeps is the city bus with its insides torn out: every seat but the driver's, their legs and the poles between them. Writes .cache/import/cars/basebus.glb and puts the kind into cars.json."""
import json, struct, numpy as np
S = '../DeadHook/assets/cars/citybus.glb'; O = '.cache/import/cars/'; d = open(S, 'rb').read(); n = struct.unpack('<I', d[12:16])[0]; g = json.loads(d[20:20 + n]); b = d[28 + n:]
def acc(i):
    a = g['accessors'][i]; v = g['bufferViews'][a['bufferView']]; o = v.get('byteOffset', 0) + a.get('byteOffset', 0); c = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']]; t = {5126: 'f4', 5125: 'u4', 5123: 'u2', 5121: 'u1'}[a['componentType']]
    return np.frombuffer(b, t, a['count'] * c, o).reshape(-1, c)
gone = 0
for x in g['nodes']:
    if x['name'] == 'body':
        for p in g['meshes'][x['mesh']]['primitives']:
            m = g['materials'][p['material']]['name']
            if m not in ('seat', 'steel', 'chrome', 'trim'): continue
            P = acc(p['attributes']['POSITION']); I = acc(p['indices']).reshape(-1, 3).astype('u4'); C = P[I].mean(1); z = C[:, 2]; ins = (abs(C[:, 0]) < 1.08) & (C[:, 1] > .5) & (C[:, 1] < 2.84)
            cut = ins & (z > -3.45) & (z < 4.95) if m != 'chrome' else ins & (z > -4.3) & (z < 4.95) & (C[:, 1] > .9)
            K = I[~cut].reshape(-1).tobytes(); gone += int(cut.sum()); a = g['accessors'][p['indices']]; b += b'\0' * (-len(b) % 4); g['bufferViews'].append(dict(buffer=0, byteOffset=len(b), byteLength=len(K))); b += K
            g['accessors'].append(dict(bufferView=len(g['bufferViews']) - 1, componentType=5125, type='SCALAR', count=len(K) // 4)); p['indices'] = len(g['accessors']) - 1
    x['name'] = 'basebus_' + x['name']; x.pop('translation', None); x.pop('rotation', None)
    if 'mesh' in x: g['meshes'][x['mesh']]['name'] = x['name']
g['buffers'][0]['byteLength'] = len(b); j = json.dumps(g).encode(); j += b' ' * (-len(j) % 4); b += b'\0' * (-len(b) % 4)
open(O + 'basebus.glb', 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(b)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(b), b'BIN\0') + b)
for f in ('Content/Data/cars.json', O + 'cars.json'):
    D = json.load(open(f)); D['basebus'] = json.loads(json.dumps(D['citybus'])); D['basebus']['spec']['pay'] = 1600; json.dump(D, open(f, 'w'))
print('triangles gone', gone)
