"""The vans with a longer, taller front than in the Godot version, as real ones have: made by its tools/build-cars.py with other measures, into assets/cars here (the Godot files stay as they are). cars.py takes these before the others. Run from the project root."""
import json, os, sys
G = os.path.abspath('../DeadHook'); O = os.path.abspath('assets/cars'); os.makedirs(O, exist_ok=True); sys.path.insert(0, G + '/tools')
src = open(G + '/tools/build-cars.py', encoding='utf8').read().replace("OUT = 'assets/cars'", "OUT = %r" % O.replace('\\', '/')); src = src[:src.index("if __name__ == '__main__':")]
ns = {'__name__': 'vans', '__file__': G + '/tools/build-cars.py'}; exec(compile(src, 'build-cars.py', 'exec'), ns); C = ns['CARS']
def longer(k, d, **q): # everything behind the windscreen moves back by d, with the back wheels; the rest as given
    c = C[k]; c['L'] += d; c['s'] = tuple(v + d for v in c['s']); c['doors'] = tuple(v + d for v in c['doors']); c['ax'] = (c['ax'][0] + q.pop('front', d * .45), c['ax'][1] + d)
    if 'posts' in c: c['posts'] = tuple(v + d for v in c['posts'])
    c.update(q)
longer('van', .34, hood=1.25, nose=1.12, belt=1.30, deck=1.32, tail=1.28, yr=2.14, rock=.35)
longer('conversion', .34, hood=1.25, nose=1.12, belt=1.29, deck=1.31, tail=1.27, yr=2.22)
longer('minivan', .18, hood=1.03, nose=.90, belt=1.07, deck=1.08, tail=1.05, yr=1.72)
longer('step', .26, hood=1.30, nose=1.20, belt=1.44, deck=1.44, tail=1.42, yr=2.70)
longer('ambulance', .20, hood=1.32, nose=1.20, belt=1.38, deck=1.38, tail=1.38, yr=2.18)
D = {}
for k in sys.argv[1:] or ('van', 'conversion', 'minivan', 'step', 'ambulance'): D[k] = ns['build'](k, C[k])
f = O + '/cars.json'; old = json.load(open(f)) if os.path.exists(f) else {}; old.update(D); json.dump(old, open(f, 'w'), indent=1)
