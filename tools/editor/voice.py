# Import the voices, every sound, the music, fonts and the other movements. Stops after 45 seconds; run again until 'left' is 0.
import unreal as U, glob, os, time
P0 = U.Paths.convert_relative_path_to_full(U.Paths.project_dir()); A = os.path.abspath(P0 + '../DeadHook/assets').replace('\\', '/'); AT = U.AssetToolsHelpers.get_asset_tools(); EAL = U.EditorAssetLibrary; t0 = time.time()
jobs = [(f, '/Game/Voice', 'V_' + os.path.basename(f)[:-4]) for f in sorted(glob.glob(A + '/voice/*.ogg'))]
jobs += [(f, '/Game/Sound', os.path.basename(f)[:-4]) for e in ('wav', 'ogg') for f in glob.glob(A + '/audio/*.' + e)] + [(f, '/Game/Sound', 'radio_' + os.path.basename(f)[:-4]) for f in glob.glob(A + '/audio/radio/*.ogg')]
todo = [j for j in jobs if not EAL.does_asset_exist(j[1] + '/' + j[2])]; n = 0
while todo and time.time() - t0 < 45:
    L = []
    for f, to, name in todo[:60]: t = U.AssetImportTask(); t.filename = f.replace('\\', '/'); t.destination_path = to; t.destination_name = name; t.automated = True; t.save = True; t.replace_existing = True; L.append(t)
    AT.import_asset_tasks(L); todo = todo[60:]; n += len(L)
R = {'done': n, 'left': len(todo), 'all': len(jobs)}
