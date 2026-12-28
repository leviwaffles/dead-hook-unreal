# Import the sounds the Unreal version uses. Run inside the editor.
import unreal as U, os
S = os.path.abspath(U.Paths.convert_relative_path_to_full(U.Paths.project_dir()) + '../DeadHook/assets/audio').replace('\\', '/'); AT = U.AssetToolsHelpers.get_asset_tools(); EAL = U.EditorAssetLibrary; T = []
N = ['rain.ogg', 'traffic.ogg'] + [n + '.wav' for n in ('engine_diesel_low', 'engine_v8_low', 'engine_four_low', 'siren_wail', 'skid', 'horn', 'clank', 'chain', 'winch', 'door_open', 'door_close', *['engine_%s_%s' % (k, q) for k in ('hog', 'scream') for q in ('idle', 'low', 'high')], *['%s_pop_%d' % (k, i) for k in ('hog', 'scream') for i in range(3)], 'crash_0', 'crash_1', 'crash_3', 'bodyfall_0', *['step_%d' % i for i in range(6)])]
for f in N: t = U.AssetImportTask(); t.filename = S + '/' + f; t.destination_path = '/Game/Sound'; t.destination_name = f[:-4]; t.automated = True; t.save = False; t.replace_existing = True; T.append(t)
AT.import_asset_tasks(T); EAL.save_directory('/Game/Sound', False, True); R = [n for n in N if not EAL.does_asset_exist('/Game/Sound/' + n[:-4])] or 'all %d in' % len(N)
