# Import everybody: bodies on one skeleton, clothes, and how they move. Run inside the editor.
import unreal as U, glob, os, time
P0 = U.Paths.convert_relative_path_to_full(U.Paths.project_dir()); S = os.path.abspath(P0 + '../DeadHook/assets/people').replace('\\', '/'); AT = U.AssetToolsHelpers.get_asset_tools(); EAL = U.EditorAssetLibrary; MEL = U.MaterialEditingLibrary; t0 = time.time(); log = {}
def task(f, to, name, o=None): t = U.AssetImportTask(); t.filename = f; t.destination_path = to; t.destination_name = name; t.automated = True; t.save = False; t.replace_existing = True; t.options = o; return t
def fbx(skel=None, anim=False):
    o = U.FbxImportUI(); o.automated_import_should_detect_type = False; o.import_as_skeletal = True; o.import_materials = not anim; o.import_textures = False; o.import_mesh = not anim; o.import_animations = anim; o.create_physics_asset = not anim
    if skel: o.skeleton = skel
    o.mesh_type_to_import = U.FBXImportType.FBXIT_ANIMATION if anim else U.FBXImportType.FBXIT_SKELETAL_MESH; return o
U.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0')
have = lambda n: EAL.does_asset_exist('/Game/People/' + n)
AT.import_asset_tasks([task(f, '/Game/People/Tex', os.path.basename(f)[:-4]) for f in glob.glob(P0 + '.cache/import/people/*.png') if not EAL.does_asset_exist('/Game/People/Tex/' + os.path.basename(f)[:-4])])
for p in EAL.list_assets('/Game/People/Tex'):
    a = EAL.load_asset(p)
    if 'normal' in a.get_name(): a.set_editor_property('srgb', False); a.set_editor_property('compression_settings', U.TextureCompressionSettings.TC_MASKS)
IDS = {'Nick': 'Male_Adult_18', **{i: i for i in ('Male_Adult_04', 'Male_Adult_03', 'Male_Adult_12', 'Female_Adult_09', 'Male_Adult_07', 'Wood_Male_01', 'Female_Adult_14', 'Police_Male_03')}}
if not have('Nick'): AT.import_asset_tasks([task(S + '/Male_Adult_18/Male_Adult_18.fbx', '/Game/People', 'Nick', fbx())])
sk = EAL.load_asset('/Game/People/Nick').skeleton
AT.import_asset_tasks([task(S + '/%s/%s.fbx' % (f, f), '/Game/People', n, fbx(sk)) for n, f in IDS.items() if not have(n)])
bones = U.DHTools.keep_bones(sk)
AN = dict(Idle='m_idle_breathe_01', Walk='m_walk_neutral_01', Run='m_run_neutral_01', Sit='m_sit_chair_breathe_01', WIdle='f_idle_breathe_01', WWalk='f_walk_neutral_01', WRun='f_run_neutral_01')
AT.import_asset_tasks([task(S + '/anim/%s.fbx' % f, '/Game/People', n, fbx(sk, True)) for n, f in AN.items() if not have(n)])
for who, f in IDS.items():
    m = EAL.load_asset('/Game/People/' + who)
    if not m: log[who] = 'MISSING'; continue
    mats = m.materials; q = []
    for i, s in enumerate(mats):
        n = str(s.material_slot_name).replace('m172', 'm156').replace('equpiment', 'equipment'); head = 'head' in n; op = 'opacity' in n; nm = 'C_%s_%s' % (who, n); p = '/Game/People/Mat/' + nm; j = EAL.load_asset(p) if EAL.does_asset_exist(p) else AT.create_asset(nm, '/Game/People/Mat', U.MaterialInstanceConstant, U.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(j, EAL.load_asset('/Game/Mat/' + ('M_ClothCut' if op else 'M_Cloth'))); c = next((EAL.load_asset(x) for x in ('/Game/People/Tex/T_%s_color' % n, '/Game/People/Tex/T_%s' % n) if EAL.does_asset_exist(x)), None); nn = '/Game/People/Tex/T_%s_normal' % n; has = EAL.does_asset_exist(nn)
        if c: MEL.set_material_instance_texture_parameter_value(j, 't_c', c)
        else: q.append('no picture for ' + n)
        if has: MEL.set_material_instance_texture_parameter_value(j, 't_n', EAL.load_asset(nn))
        tint = (.52, .50, .50) if 'm007_head' in n else (.71, .64, .60) if head else (.073, .078, .106) if who == 'Nick' else (.02, .02, .022) if 'pistol' in n else (.50, .56, .72) if 'm007' in n else (.8, .8, .82)
        for k, v in dict(has_n=1. if has else 0., cloth=0. if head else 1., rough=.72 if 'm007_head' in n else .55 if head else .8, desat=.35 if 'm007' in n else 0.).items(): MEL.set_material_instance_scalar_parameter_value(j, k, v)
        MEL.set_material_instance_vector_parameter_value(j, 'tint', U.LinearColor(*tint, 1.)); s.set_editor_property('material_interface', j); mats[i] = s; q.append(n)
    m.set_editor_property('materials', mats); log[who] = q + [round(m.get_bounds().box_extent.z)]
EAL.save_directory('/Game/People', False, True); R = {'who': log, 'bones': bones, 'moves': [n for n in AN if have(n)], 's': round(time.time() - t0)}
