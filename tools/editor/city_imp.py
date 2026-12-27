# Import the textures and the city meshes (City_*.glb; file numbers as arguments). Run inside the editor.
import unreal, os, glob, time
D = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + '.cache/import/'
t0 = time.time(); AT = unreal.AssetToolsHelpers.get_asset_tools(); EAL = unreal.EditorAssetLibrary
tasks = []
for f in sorted(glob.glob(D + 'tex/*.png')):
    n = os.path.splitext(os.path.basename(f))[0]
    if EAL.does_asset_exist('/Game/Tex/' + n): continue
    t = unreal.AssetImportTask(); t.filename = f; t.destination_path = '/Game/Tex'; t.destination_name = n; t.automated = True; t.save = False; t.replace_existing = True; tasks.append(t)
AT.import_asset_tasks(tasks); n_tex = 0
LIN = ('_n', '_r', '_nor_gl_1k', '_arm_1k', '_rough_1k', '_metal_1k', '_opacity_1k', '_n_1k')
for p in EAL.list_assets('/Game/Tex'):
    a = EAL.load_asset(p)
    if not isinstance(a, unreal.Texture2D): continue
    n = a.get_name(); lin = n.endswith(LIN); a.set_editor_property('srgb', not lin)
    a.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_MASKS if lin else unreal.TextureCompressionSettings.TC_DEFAULT); a.set_editor_property('lod_group', unreal.TextureGroup.TEXTUREGROUP_WORLD); n_tex += 1
t1 = time.time()
g = unreal.InterchangeGenericAssetsPipeline(); g.set_editor_property('use_source_name_for_asset', False)
m = g.get_editor_property('mesh_pipeline'); 
for k, v in dict(import_static_meshes=True, combine_static_meshes=False, build_nanite=True, generate_lightmap_u_vs=False, collision=False, build_reversed_index_buffer=False).items():
    try: m.set_editor_property(k, v)
    except Exception as e: print('mesh option', k, e)
mp = g.get_editor_property('material_pipeline'); mp.set_editor_property('import_materials', True)
try: mp.get_editor_property('texture_pipeline').set_editor_property('import_textures', False)
except Exception as e: print('tex option', e)
c = g.get_editor_property('common_meshes_properties')
for k, v in dict(recompute_normals=False, recompute_tangents=False, vertex_color_import_option=unreal.InterchangeVertexColorImportOption.IVCIO_REPLACE).items():
    try: c.set_editor_property(k, v)
    except Exception as e: print('common option', k, e)
o = unreal.InterchangePipelineStackOverride(); o.add_pipeline(g)
import sys
F = sorted(glob.glob(D + 'City_*.glb')); done = []
for f in F:
    n = os.path.basename(f)[:-4]; pick = [a for a in (ARGS if 'ARGS' in globals() else [])]
    if pick and n[5:] not in pick: continue
    t = unreal.AssetImportTask(); t.filename = f; t.destination_path = '/Game/City'; t.automated = True; t.save = False; t.replace_existing = True; t.options = o; AT.import_asset_tasks([t]); done.append(n)
    for x in EAL.list_assets('/Game/City'): # the materials that come along are not wanted
        pass
R = {'textures': n_tex, 'files': done, 'assets': len(EAL.list_assets('/Game/City')), 's': round(time.time() - t0)}
EAL.save_directory('/Game/Tex', True, True); EAL.save_directory('/Game/City', True, True)
