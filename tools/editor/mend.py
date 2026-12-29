# The concrete behind the slits (tools/mend.py). Run inside the editor.
import unreal
P0 = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()); EAL = unreal.EditorAssetLibrary
src = open(P0 + 'Tools/editor/deep_imp.py', encoding='utf8').read(); src = src[src.index("g = unreal.Interchange"):src.index("import sys\nF =")]; exec(src)
t = unreal.AssetImportTask(); t.filename = P0 + '.cache/import/Mend.glb'; t.destination_path = '/Game/City'; t.automated = True; t.save = False; t.replace_existing = True; t.options = o; unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
M = {str(s.material_slot_name): s.material_interface for s in EAL.load_asset('/Game/City/C_D0334').static_materials}; R = [list((k, v.get_name() if v else None) for k, v in M.items())]
W = next((v for k, v in M.items() if v and 'concrete' in (k + v.get_name()).lower()), None) or list(M.values())[0]; R.append(W.get_name())
for n in range(9000, 9100):
    if not EAL.does_asset_exist('/Game/City/C_D%d' % n): break
    a = EAL.load_asset('/Game/City/C_D%d' % n); unreal.DHTools.dress(a, [W for _ in a.static_materials], False); EAL.save_loaded_asset(a, False)
R.append(n - 9000)
