# The bus again from .cache/import/cars/basebus.glb, in the materials it wears now. Run inside the editor, also without graphics.
import unreal as U
P0 = U.Paths.convert_relative_path_to_full(U.Paths.project_dir()); EAL = U.EditorAssetLibrary
src = open(P0 + 'Tools/editor/cars.py', encoding='utf8').read(); AT = U.AssetToolsHelpers.get_asset_tools(); exec(src[src.index('def pipe('):src.index('o = pipe();')])
Ns = [a for a in ('basebus_body', 'basebus_door', 'basebus_steps') if EAL.does_asset_exist('/Game/Cars/' + a)]; old = {n: {str(s.material_slot_name): s.material_interface for s in EAL.load_asset('/Game/Cars/' + n).static_materials} for n in Ns}
AT.import_asset_tasks([bring(P0 + '.cache/import/cars/basebus.glb', '/Game/Cars', pipe())]); SM = U.get_editor_subsystem(U.StaticMeshEditorSubsystem); bad = []; b = None
for n in Ns:
    a = EAL.load_asset('/Game/Cars/' + n); W = [old[n].get(str(s.material_slot_name)) for s in a.static_materials]; bad += [n + ':' + str(s.material_slot_name) for s, w in zip(a.static_materials, W) if not w]; U.DHTools.dress(a, W, False)
    if n == 'basebus_body' and SM.get_lod_count(a) < 3:
        o = U.StaticMeshReductionOptions(); o.auto_compute_lod_screen_size = False; o.reduction_settings = [U.StaticMeshReductionSettings(q, z) for q, z in ((1., 1.), (.4, .28), (.12, .1))]; SM.set_lods(a, o)
    EAL.save_loaded_asset(a, False)
a = EAL.load_asset('/Game/Cars/basebus_body'); R = {'bad': bad, 'lods': SM.get_lod_count(a), 'slots': len(a.static_materials), 'box': str(a.get_bounding_box())}
