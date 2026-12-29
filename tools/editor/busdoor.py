# The side door of the bus: the cut body, the door, the steps, and the same hole in what hangs in and on it. Run inside the editor.
import unreal
P0 = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()); EAL = unreal.EditorAssetLibrary
old = {n: {str(s.material_slot_name): s.material_interface for s in EAL.load_asset('/Game/City/' + n).static_materials} for n in ('C_D0014', 'C_D0001', 'C_D0011')}
src = open(P0 + 'Tools/editor/deep_imp.py', encoding='utf8').read(); src = src[src.index("g = unreal.Interchange"):src.index("import sys\nF =")]; exec(src)
t = unreal.AssetImportTask(); t.filename = P0 + '.cache/import/Busdoor.glb'; t.destination_path = '/Game/City'; t.automated = True; t.save = False; t.replace_existing = True; t.options = o; unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
bad = []
for n, m in (('C_D0014', 'C_D0014'), ('C_D8014', 'C_D0014'), ('C_D0001', 'C_D0001'), ('C_D8001', 'C_D0001'), ('C_D0011', 'C_D0011')):
    a = EAL.load_asset('/Game/City/' + n); W = [old[m].get(str(s.material_slot_name)) for s in a.static_materials]; bad += [n for w in W if not w]; unreal.DHTools.dress(a, W, False); EAL.save_loaded_asset(a, False)
ARGS = ['basebus']; exec(open(P0 + 'Tools/editor/cars.py', encoding='utf8').read()); R['bad'] = bad
