"""What came out of ue_deep.tscn (.cache/deep) -> Deep_N.glb, deep_mats.json, and its sets put into Content/Data/city.json over the old ones; Content/Data/deep.json says where everything is.
Goes the way of city.py, with numbers of its own for meshes (C_D...) and materials (from 20000)."""
import json, re
s = open('tools/city.py', encoding='utf8').read()
def r(a, b, n=1):
    global s
    assert s.count(a) == n, (a, s.count(a)); s = s.replace(a, b)
r("SRC = '.cache/city'", "SRC = '.cache/deep'"); r("City_*.glb", "Deep_*.glb"); r("City_%d.glb", "Deep_%d.glb"); r("'C_%04d'", "'C_D%04d'"); r("'M%d' % m", "'M%d' % (m + 20000)"); r("keep = {str(k): M[k]", "keep = {str(k + 20000): M[k]"); r("/city_mats.json", "/deep_mats.json")
i = s.index("json.dump({'sets': sets, 'doors'"); j = s.index("print('meshes', len(made)")
s = s[:i] + """
C = json.load(open('Content/Data/city.json')); C['sets'].update(sets); C['doors'] = [d for d in C['doors'] if d['set'] not in sets] + S['doors']; json.dump(C, open('Content/Data/city.json', 'w'), separators=(',', ':'))
json.dump(json.load(open(SRC + '/deep.json', encoding='utf8')), open('Content/Data/deep.json', 'w', encoding='utf8', newline='\\n'), separators=(',', ':'), ensure_ascii=False)
""" + s[j:].replace("'story', os.path.getsize('Content/Data/story.json')", "sorted(sets)")
exec(compile(s, 'city.py', 'exec'))
