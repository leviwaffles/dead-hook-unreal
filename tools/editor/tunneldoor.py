# The wall beside the roll-up door in the subway (tools/tunneldoor.py). Run inside the editor.
import unreal
P0 = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()); EAL = unreal.EditorAssetLibrary
src = open(P0 + 'Tools/editor/deep_imp.py', encoding='utf8').read(); src = src[src.index("g = unreal.Interchange"):src.index("import sys\nF =")]; exec(src)
for F, N in (('Tunneldoor', 'C_E0001'), ('Tunnelplug', 'C_E0002')):
    t = unreal.AssetImportTask(); t.filename = P0 + '.cache/import/%s.glb' % F; t.destination_path = '/Game/City'; t.automated = True; t.save = False; t.replace_existing = True; t.options = o; unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    S = EAL.load_asset('/Game/City/C_D0343').static_materials; W = S[1].material_interface # the wall of that piece of tunnel
    a = EAL.load_asset('/Game/City/' + N); unreal.DHTools.dress(a, [W for _ in a.static_materials], False); EAL.save_loaded_asset(a, False)
    unreal.log_warning('TUNNELDOOR %s %s %s %s' % ([(str(s.material_slot_name), s.material_interface.get_name()) for s in S][:4], W.get_name(), a.get_bounding_box(), len(a.static_materials)))
unreal.SystemLibrary.quit_editor()
