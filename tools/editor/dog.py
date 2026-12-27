# The dog: one skinned body, a collar of its own, plain materials
import unreal as U, os
P0 = U.Paths.convert_relative_path_to_full(U.Paths.project_dir()); F = os.path.abspath(P0 + '../DeadHook/assets/dog/dog.glb').replace('\\', '/'); AT = U.AssetToolsHelpers.get_asset_tools(); EAL = U.EditorAssetLibrary; MEL = U.MaterialEditingLibrary
if not EAL.does_directory_exist('/Game/Dog') or not EAL.list_assets('/Game/Dog'):
    t = U.AssetImportTask(); t.filename = F; t.destination_path = '/Game/Dog'; t.automated = True; t.save = False; t.replace_existing = True; AT.import_asset_tasks([t])
R = [(a, EAL.load_asset(a).get_class().get_name()) for a in EAL.list_assets('/Game/Dog')]
