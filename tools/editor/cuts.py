# Doors and lids of the cars (tools/cuts.py), dressed like the body they came from. Run inside the editor.
import unreal as U, glob, os
P0 = U.Paths.convert_relative_path_to_full(U.Paths.project_dir()); EAL = U.EditorAssetLibrary; AT = U.AssetToolsHelpers.get_asset_tools()
src = open(P0 + 'Tools/editor/cars.py', encoding='utf8').read(); exec(src[src.index('def pipe('):src.index('o = pipe(); AT.')])
fs = sorted(glob.glob(P0 + '.cache/import/cuts/*.glb')); AT.import_asset_tasks([bring(f, '/Game/Cars', pipe()) for f in fs]); n = 0; bad = []
for f in fs:
    k = os.path.basename(f)[:-4]; body = EAL.load_asset('/Game/Cars/%s_body' % k); M = {str(s.material_slot_name): s.material_interface for s in body.static_materials}
    for w in ['shell'] + ['part%d' % i for i in range(1, 8)]:
        p = '/Game/Cars/%s_%s' % (k, w)
        if not EAL.does_asset_exist(p): continue
        a = EAL.load_asset(p); L = [M.get(str(s.material_slot_name)) for s in a.static_materials]; bad += [k + ':' + str(s.material_slot_name) for s, m in zip(a.static_materials, L) if not m]; U.DHTools.dress(a, L, False); EAL.save_loaded_asset(a, False); n += 1
U.log_warning('CUTS %d %s' % (n, bad)); U.SystemLibrary.quit_editor()
