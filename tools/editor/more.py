# Fonts and the other movements
import unreal as U, glob, os
P0 = U.Paths.convert_relative_path_to_full(U.Paths.project_dir()); A = os.path.abspath(P0 + '../DeadHook/assets').replace('\\', '/'); AT = U.AssetToolsHelpers.get_asset_tools(); EAL = U.EditorAssetLibrary
L = []
for f in glob.glob(A + '/fonts/*.ttf') + glob.glob(A + '/fonts/*.otf'):
    t = U.AssetImportTask(); t.filename = f.replace('\\', '/'); t.destination_path = '/Game/Fonts'; t.destination_name = 'Face_' + os.path.basename(f)[:-4].replace('-', '_'); t.automated = True; t.save = True; t.replace_existing = True; L.append(t)
AT.import_asset_tasks(L)
U.SystemLibrary.execute_console_command(None, 'Interchange.FeatureFlags.Import.FBX 0'); sk = EAL.load_asset('/Game/People/Nick').skeleton; M = []
for n, f in dict(Phone='m_cell_phone_talk_02', Crouch='m_crouch_idle', Angry='m_idle_angry_02', Around='m_idle_look_around_01', Sprint='m_run_fast_01', Cool='m_walk_cool_01').items():
    o = U.FbxImportUI(); o.automated_import_should_detect_type = False; o.import_as_skeletal = True; o.import_materials = False; o.import_textures = False; o.import_mesh = False; o.import_animations = True; o.create_physics_asset = False; o.skeleton = sk; o.mesh_type_to_import = U.FBXImportType.FBXIT_ANIMATION
    t = U.AssetImportTask(); t.filename = A + '/people/anim/%s.fbx' % f; t.destination_path = '/Game/People'; t.destination_name = n; t.automated = True; t.save = True; t.replace_existing = True; t.options = o; M.append(t)
AT.import_asset_tasks(M)
R = {'fonts': EAL.list_assets('/Game/Fonts'), 'moves': [n for n in ('Phone', 'Crouch', 'Angry', 'Around', 'Sprint', 'Cool') if EAL.does_asset_exist('/Game/People/' + n)], 'bones': []}
