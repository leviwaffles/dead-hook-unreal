# Put the materials on the city meshes. Run inside the editor.
import unreal as U, time
EAL = U.EditorAssetLibrary; t0 = time.time(); inst = {}; ch = 0; bad = 0; none = EAL.load_asset('/Game/Mat/M_Std'); n = 0; miss = set()
for p in EAL.list_assets('/Game/City', False):
    if not p.split('/')[-1].startswith('C_'): continue
    a = EAL.load_asset(p); n += 1; want = []
    if not isinstance(a, U.StaticMesh): bad += 1; continue
    for s in a.static_materials:
        k = str(s.material_slot_name).split('_')[0][1:]
        if k not in inst: q = '/Game/Mat/I/K%s' % k; inst[k] = EAL.load_asset(q) if k.isdigit() and EAL.does_asset_exist(q) else none
        if inst[k] is none: miss.add(k)
        want.append(inst[k])
    ch += U.DHTools.dress(a, want, False)
EAL.save_directory('/Game/City', True, True); R = {'meshes': n, 'dressed': ch, 'bad': bad, 'no material': sorted(miss)[:10], 's': round(time.time() - t0)}
