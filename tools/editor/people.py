# Import Nick: body, clothes and the four moves. Run inside the editor.
import unreal as U, glob, os, time
P0 = U.Paths.convert_relative_path_to_full(U.Paths.project_dir()); S = os.path.abspath(P0 + '../DeadHook/assets/people').replace('\\', '/'); AT = U.AssetToolsHelpers.get_asset_tools(); EAL = U.EditorAssetLibrary; MEL = U.MaterialEditingLibrary; t0 = time.time(); log = []
def task(f, to, name, o=None): t = U.AssetImportTask(); t.filename = f; t.destination_path = to; t.destination_name = name; t.automated = True; t.save = False; t.replace_existing = True; t.options = o; return t
def fbx(skel=None):
    o = U.FbxImportUI(); o.automated_import_should_detect_type = False; o.import_as_skeletal = True; o.import_materials = skel is None; o.import_textures = False
    if skel: o.import_mesh = False; o.import_animations = True; o.skeleton = skel; o.mesh_type_to_import = U.FBXImportType.FBXIT_ANIMATION
    else: o.import_mesh = True; o.import_animations = False; o.mesh_type_to_import = U.FBXImportType.FBXIT_SKELETAL_MESH; o.create_physics_asset = True
    return o
if 'dress' not in ARGS:
    U.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
    AT.import_asset_tasks([task(f, '/Game/People/Tex', os.path.basename(f)[:-4]) for f in glob.glob(P0 + '.cache/import/people/*.png')])
    for p in EAL.list_assets('/Game/People/Tex'):
        a = EAL.load_asset(p)
        if 'normal' in a.get_name(): a.set_editor_property('srgb', False); a.set_editor_property('compression_settings', U.TextureCompressionSettings.TC_MASKS)
    AT.import_asset_tasks([task(S + '/Male_Adult_18/Male_Adult_18.fbx', '/Game/People', 'Nick', fbx())])
    m = EAL.load_asset('/Game/People/Nick'); sk = m.skeleton
    AT.import_asset_tasks([task(S + '/anim/%s.fbx' % f, '/Game/People', n, fbx(sk)) for n, f in (('Idle', 'm_idle_breathe_01'), ('Walk', 'm_walk_neutral_01'), ('Run', 'm_run_neutral_01'), ('Sit', 'm_sit_chair_breathe_01'))])
m = EAL.load_asset('/Game/People/Nick')
mats = m.materials
for i, s in enumerate(mats):
    n = str(s.material_slot_name); part = 'head' if 'head' in n else 'body'; p = '/Game/People/Nick_' + n; j = EAL.load_asset(p) if EAL.does_asset_exist(p) else AT.create_asset('Nick_' + n, '/Game/People', U.MaterialInstanceConstant, U.MaterialInstanceConstantFactoryNew()); MEL.set_material_instance_parent(j, EAL.load_asset('/Game/Mat/M_Cloth'))
    c = EAL.load_asset('/Game/People/Tex/T_m023_%s_color' % part); nn = '/Game/People/Tex/T_m023_%s_normal' % part; MEL.set_material_instance_texture_parameter_value(j, 't_c', c); has = EAL.does_asset_exist(nn)
    if has: MEL.set_material_instance_texture_parameter_value(j, 't_n', EAL.load_asset(nn))
    MEL.set_material_instance_scalar_parameter_value(j, 'has_n', 1. if has else 0.); MEL.set_material_instance_scalar_parameter_value(j, 'cloth', 0. if part == 'head' else 1.); MEL.set_material_instance_scalar_parameter_value(j, 'rough', .55 if part == 'head' else .8); MEL.set_material_instance_vector_parameter_value(j, 'tint', U.LinearColor(.71, .64, .60, 1.) if part == 'head' else U.LinearColor(.073, .078, .106, 1.))
    s.set_editor_property('material_interface', j); mats[i] = s; log.append(n)
m.set_editor_property('materials', mats); EAL.save_directory('/Game/People', False, True); b = m.get_bounds()
R = {'slots': log, 'size': str(b.box_extent), 'centre': str(b.origin), 'assets': [(p.split('.')[-1], EAL.load_asset(p).get_class().get_name()) for p in EAL.list_assets('/Game/People')], 'len': [round(EAL.load_asset('/Game/People/' + n).get_play_length(), 2) for n in ('Idle', 'Walk', 'Run', 'Sit') if EAL.does_asset_exist('/Game/People/' + n)], 's': round(time.time() - t0)}
