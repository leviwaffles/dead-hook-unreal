"""The passage from the garage to the trains alone (ue_tunnel.tscn, .cache/tunnel): see deep.py, which this is a copy of; meshes C_T..., materials from 30000, file Deep_t0.glb, and nothing but that set is replaced.
What came out of ue_deep.tscn (.cache/deep) -> Deep_N.glb, deep_mats.json, and its sets put into Content/Data/city.json over the old ones; Content/Data/deep.json says where everything is.
Goes the way of city.py, with numbers of its own for meshes (C_D...) and materials (from 30000)."""
import json, re
s = open('tools/city.py', encoding='utf8').read()
def r(a, b, n=1):
    global s
    assert s.count(a) == n, (a, s.count(a)); s = s.replace(a, b)
r("SRC = '.cache/city'", "SRC = '.cache/tunnel'"); r("City_*.glb", "Deep_t*.glb"); r("City_%d.glb", "Deep_t%d.glb"); r("'C_%04d'", "'C_T%04d'"); r("'M%d' % m", "'M%d' % (m + 30000)"); r("keep = {str(k): M[k]", "keep = {str(k + 30000): M[k]"); r("/city_mats.json", "/deep_mats.json")
i = s.index("json.dump({'sets': sets, 'doors'"); j = s.index("print('meshes', len(made)")
s = s[:i] + """
C = json.load(open('Content/Data/city.json')); C['sets'].update(sets); C['doors'] = [d for d in C['doors'] if d['set'] not in sets] + S['doors']; json.dump(C, open('Content/Data/city.json', 'w'), separators=(',', ':'))
""" + s[j:].replace("'story', os.path.getsize('Content/Data/story.json')", "sorted(sets)")
exec(compile(s, 'city.py', 'exec'))
# the house next door stands round the shaft, and the ground is open over it: as wide as the passage is now
C = json.load(open('Content/Data/city.json')); B = C['sets']['home']['b']; old = [b for b in B if abs(b[9] - 48) < .05 and abs(b[10] - 1.35) < .05 and abs(b[11] + 12.15) < .05 and abs(b[12] - 16) < .05]
for b in old:
    B.remove(b)
    for x0, x1, z0, z1 in ((40., 44.3, -14., -10.3), (55.2, 56., -14., -10.3), (44.3, 55.2, -14., -13.4)): B.append(b[:9] + [(x0 + x1) / 2, 1.35, (z0 + z1) / 2, x1 - x0, 2.7, z1 - z0])
json.dump(C, open('Content/Data/city.json', 'w'), separators=(',', ':')); p = 'Content/Data/story.json'; s = open(p, encoding='utf8', newline='').read(); s = s.replace('[40.2000007629395,-10.5,15.1000003814697,6.5]', '[40.2000007629395,-13.6,15.1000003814697,9.6]'); open(p, 'w', encoding='utf8', newline='').write(s); print('house next door:', len(old), 'cut')
