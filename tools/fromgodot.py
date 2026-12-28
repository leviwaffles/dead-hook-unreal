"""Takes a save of the Godot game over into one for this game: fromgodot.py <progress.cfg> <progress.json out>. Reads the first, writes the second."""
import json, math, sys, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'gd')); from gd import load
d = load(sys.argv[1]); r = d['roam']; h = d['house']['all']; cr = d['crime']; u = h.get('under', {}); den = u.get('den', {})
g = []
for c in r['garage'] + r['yard']:
    x, _, z = c['at']; y = c['yaw']; q = c['color']
    g.append(dict(kind=c['kind'], colour='(R=%f,G=%f,B=%f,A=1.000000)' % tuple(q[:3]), hp=round(c['hp'], 1), slot=-1, yard=False, x=round(x, 3), y=round(z, 3), yaw=round(math.degrees(math.atan2(-math.cos(y), -math.sin(y))), 2)))
parts = sum(p['worth'] for p in cr['parts']); bills = sum(b[1] for b in den.get('bills', []) if b[2]); gear = h.get('gear', {}); rev = gear.get('revolver', {}).get('in', 0)
tips = []
for t in h['tips']:
    a = t['at']; at = [0, 0, 0] if any(not math.isfinite(float(v)) for v in a) else [a[0] * 100, a[2] * 100, a[1] * 100]
    tips.append({'sort': t['sort'], 'kind': t['kind'], 'from': t['from'], 'text': t['text'], 'at': 'X=%.3f Y=%.3f Z=%.3f' % tuple(at), 'id': t['id'], 'worth': t['worth'], 'who': 0, 'lie': t['lie']})
names = {'revolver': 'pistol'}
o = dict(version=1, reached=d['story']['reached'], cash=r['cash'] + h.get('safe', 0) + parts + bills, ammo=h['shots'].get('revolver', 0) + h['stock'].get('revolver', 0) + rev, beaten=d['city']['beaten'], own=int(h['own']), safe=0, hand='',
    fix=h['fix'], truck=r['truck'], goods={}, arms={names.get(a, a): 1 for a in h['arms']}, heat={}, blocks={}, guests=[], tips=tips, number=max([h['serial']] + [t['id'] for t in tips]) + 1, plan=0, food=h['food'], trouble=h['trouble'],
    prep={'deep_been': 511 if len(den.get('been', [])) >= 9 else 0, 'deep_beat': int(bool(den.get('beat')))}, times={'deep_toll': den.get('toll', 0) if den.get('beat') else 0}, shipment=[], garage=g)
json.dump(o, open(sys.argv[2], 'w', encoding='utf-8', newline='\n'), indent=1); print('night %d, $%d (cash %d, safe %d, parts %d, bills %d), %d cars, %d rounds, %d tips, %d garage things' % (o['reached'], o['cash'], r['cash'], h['safe'], parts, bills, len(g), o['ammo'], len(tips), sum(h['fix'].values())))
