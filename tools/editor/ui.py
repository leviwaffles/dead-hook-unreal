# The tow hook of the loading screen and the photographs of the map. Run inside the editor.
import json
exec(open(__import__('unreal').Paths.convert_relative_path_to_full(__import__('unreal').Paths.project_dir()) + 'tools/editor/bikes.py', encoding='utf8').read().split("o = pipe();")[0])
D = P0 + '.cache/import/ui/'; F = '/Game/UI'; T = [bring(f.replace('\\', '/'), F, None, os.path.basename(f)[:-4]) for f in glob.glob(D + '*.png')]
for t in T: t.options = None
AT.import_asset_tasks(T); R = {}
for f in glob.glob(D + '*.png'):
    n = os.path.basename(f)[:-4]; a = EAL.load_asset(F + '/' + n); a.set_editor_property('srgb', True); a.set_editor_property('never_stream', True)
    if n == 'Hook': a.set_editor_property('compression_settings', U.TextureCompressionSettings.TC_EDITOR_ICON)
    a.set_editor_property('lod_group', U.TextureGroup.TEXTUREGROUP_UI); a.set_editor_property('mip_gen_settings', U.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE if (a.blueprint_get_size_y() % 4) == 0 else U.TextureMipGenSettings.TMGS_NO_MIPMAPS); EAL.save_loaded_asset(a); R[n] = [a.blueprint_get_size_x(), a.blueprint_get_size_y()]
