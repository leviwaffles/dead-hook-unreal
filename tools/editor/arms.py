# Import the weapons (tools/arms.py made them), their looks and the pictures of the ring. Run inside the editor.
import json
exec(open(__import__('unreal').Paths.convert_relative_path_to_full(__import__('unreal').Paths.project_dir()) + 'tools/editor/bikes.py', encoding='utf8').read().split("o = pipe();")[0])
D = P0 + '.cache/import/arms/'; F = '/Game/Arms'
EAL.delete_directory(F); AT.import_asset_tasks([bring(D + 'Arms.glb', F, pipe())]); L = [EAL.load_asset(p) for p in EAL.list_assets(F)]
T = []
for f in glob.glob(D + '*.png'): T.append(bring(f.replace('\\', '/'), F, None, os.path.basename(f)[:-4]))
for t in T: t.options = None
AT.import_asset_tasks(T)
for f in glob.glob(D + '*.png'):
    n = os.path.basename(f)[:-4]; a = EAL.load_asset(F + '/' + n); li = n.endswith(('arm', 'nor_gl')) and n.startswith('T_'); a.set_editor_property('srgb', not li); a.set_editor_property('compression_settings', U.TextureCompressionSettings.TC_MASKS if li else U.TextureCompressionSettings.TC_EDITOR_ICON if n.startswith('Pic_') else U.TextureCompressionSettings.TC_DEFAULT)
    if n.startswith('Pic_'): a.set_editor_property('lod_group', U.TextureGroup.TEXTUREGROUP_UI); a.set_editor_property('mip_gen_settings', U.TextureMipGenSettings.TMGS_NO_MIPMAPS)
lin = lambda c: [(x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4) for x in c[:3]]
def inst(name, parent, sc={}, ve={}, te={}):
    p = F + '/' + name; i = EAL.load_asset(p) if EAL.does_asset_exist(p) else AT.create_asset(name, F, U.MaterialInstanceConstant, U.MaterialInstanceConstantFactoryNew()); MEL.set_material_instance_parent(i, EAL.load_asset('/Game/Mat/' + parent))
    for k, v in sc.items(): MEL.set_material_instance_scalar_parameter_value(i, k, float(v))
    for k, v in ve.items(): MEL.set_material_instance_vector_parameter_value(i, k, U.LinearColor(*(list(v) + [1.])))
    for k, v in te.items(): MEL.set_material_instance_texture_parameter_value(i, k, v)
    return i
M = {}
for n, m in json.load(open(D + 'mats.json')).items():
    c = m.get('t_c') or ''; t = m.get('tint'); s = float(m.get('scale') or 1)
    if not c: M[n] = inst('Look_' + n, 'M_Std', dict(has_c=1, has_r=1, has_n=1, rough=1, metal=1), {'albedo': (1, 1, 1)}, dict(t_c=EAL.load_asset(F + '/T_crowbar_diff'), t_a=EAL.load_asset(F + '/T_crowbar_diff'), t_r=EAL.load_asset(F + '/T_crowbar_arm'), t_n=EAL.load_asset(F + '/T_crowbar_nor_gl')))
    elif 'shutter' in c: M[n] = inst('Look_' + n, 'M_CarPart', dict(uv=2, metal=.85, rough=.36, mottle=.4, has_c=0), {'tint': lin(t)})
    elif 'plaster' in c: M[n] = inst('Look_' + n, 'M_CarPart', dict(uv=2, metal=0, rough=.38, mottle=.35, has_c=0), {'tint': lin(t)})
    elif 'leather' in c: M[n] = inst('Look_' + n, 'M_CarPart', dict(uv=4, metal=.9 if t[0] < .1 else 0, rough=.7, mottle=.15, has_c=0), {'tint': lin(t)})
    else: q = 'wood'; M[n] = inst('Look_' + n, 'M_CarPart', dict(uv=s if q == 'wood' else 4, metal=0, rough=.6 if q == 'wood' else .85, mottle=.2, has_c=1), {'tint': lin(t)}, {'t_c': EAL.load_asset('/Game/Tex/T_%s_c' % q)})
R = {}
for a in L:
    if isinstance(a, U.StaticMesh):
        for i, sm in enumerate(a.static_materials): a.set_material(i, M[str(sm.material_slot_name)] if str(sm.material_slot_name) in M else M[sm.material_interface.get_name()])
        b = a.get_bounding_box(); R[a.get_name()] = [round(v, 1) for v in (b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z)]
for p in EAL.list_assets(F):
    a = EAL.load_asset(p)
    if isinstance(a, U.Material): EAL.delete_loaded_asset(a)
EAL.save_directory(F, False, True); R['all'] = [p.split('.')[-1] for p in EAL.list_assets(F)]
