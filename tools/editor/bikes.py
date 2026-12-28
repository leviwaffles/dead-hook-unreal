# Import the motorcycles, with their materials (as cars.py does the cars). Run inside the editor.
SUB = 'bikes'
import unreal as U, os, glob, time, json
P0 = U.Paths.convert_relative_path_to_full(U.Paths.project_dir()); D = P0 + '.cache/import/' + SUB + '/'; AT = U.AssetToolsHelpers.get_asset_tools(); EAL = U.EditorAssetLibrary; MEL = U.MaterialEditingLibrary; t0 = time.time()
def pipe(skel=False, anim=None):
    g = U.InterchangeGenericAssetsPipeline(); g.set_editor_property('use_source_name_for_asset', False); m = g.get_editor_property('mesh_pipeline')
    for k, v in dict(import_static_meshes=not skel, import_skeletal_meshes=skel, combine_static_meshes=False, build_nanite=False, generate_lightmap_u_vs=False, collision=False, create_physics_asset=skel).items():
        try: m.set_editor_property(k, v)
        except Exception as e: print('mesh option', k, e)
    g.get_editor_property('material_pipeline').set_editor_property('import_materials', True)
    a = g.get_editor_property('animation_pipeline'); a.set_editor_property('import_animations', bool(anim))
    if anim: c = g.get_editor_property('common_skeletal_meshes_and_animations_properties'); c.set_editor_property('skeleton', anim); c.set_editor_property('import_only_animations', True)
    o = U.InterchangePipelineStackOverride(); o.add_pipeline(g); return o
def bring(f, to, o, name=''):
    t = U.AssetImportTask(); t.filename = f; t.destination_path = to; t.destination_name = name; t.automated = True; t.save = False; t.replace_existing = True; t.options = o; return t
o = pipe(); AT.import_asset_tasks([bring(f, '/Game/Cars', o) for f in sorted(glob.glob(D + (ARGS[0] if ARGS else '*') + '.glb'))])
lin = lambda c: [(x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4) for x in c[:3]]
def inst(name, parent, sc={}, ve={}, te={}, folder='/Game/Cars/Mat'):
    p = folder + '/' + name; i = EAL.load_asset(p) if EAL.does_asset_exist(p) else AT.create_asset(name, folder, U.MaterialInstanceConstant, U.MaterialInstanceConstantFactoryNew()); MEL.set_material_instance_parent(i, EAL.load_asset('/Game/Mat/' + parent))
    for k, v in sc.items(): MEL.set_material_instance_scalar_parameter_value(i, k, float(v))
    for k, v in ve.items(): MEL.set_material_instance_vector_parameter_value(i, k, U.LinearColor(*(v if len(v) == 4 else list(v) + [1.])))
    for k, v in te.items(): MEL.set_material_instance_texture_parameter_value(i, k, v)
    return i
# part: texture, uv, tint, metal, rough, mottle
T = {'chrome': ('', 2, (.62, .63, .64), 1, .14, .35), 'mirror': ('', 1, (.8, .82, .85), 1, .02), 'trim': ('leather', 3, (.045, .05, .055), 0, .85), 'vinyl': ('leather', 5, (.075, .062, .052), 0, .8), 'cargo': ('', 1.1, (.42, .42, .41), .05, .42, .08), 'stripe': ('', 3, (.42, .06, .015), 0, .4, .1), 'dash': ('leather', 5, (.075, .09, .105), 0, .9), 'wheelrim': ('leather', 9, (.05, .055, .06), 0, .75), 'seat': ('leather', 2.2, (.17, .17, .19), 0, .95), 'door': ('leather', 2.6, (.13, .14, .16), 0, .95),
 'carpet': ('denim', 3, (.1, .1, .11), 0, 1), 'liner': ('denim', 4, (.24, .24, .23), 0, 1), 'wood': ('wood', 2, (.55, .3, .16), 0, .6), 'under': ('', 1.5, (.12, .10, .09), .2, .9, .6), 'steel': ('', 1.3, (.032, .033, .036), .25, .48, .55), 'rig': ('', 1.6, (.05, .052, .056), .35, .46, .6), 'yellow': ('', 2, (.85, .55, .06), .1, .5, .3), 'rubber': ('leather', 4, (.02, .02, .021), 0, .92), 'rig_edge': ('', 1.6, (.09, .092, .098), .5, .42, .5), 'grate': ('', 3, (.16, .16, .165), .7, .5, .6), 'tire': ('asphaltWorn', 4, (.055, .055, .058), 0, .8), 'whitewall': ('', 1, (.62, .61, .57), 0, .8), 'rim': ('', 2, (.46, .47, .48), .95, .3, .5), 'reflector': ('', 1, (.75, .76, .78), 1, .22), 'plate': ('', 1, (.55, .5, .35), 0, .5), 'gauges': ('', 1, (.03, .03, .03), 0, .5), 'radio': ('', 1, (.03, .03, .03), 0, .5)}
L = {'lamp_head': ((.85, .9, .95), (1, .87, .66)), 'lamp_tail': ((.42, .012, .01), (1, .03, .015)), 'lamp_turn': ((.8, .28, .02), (1, .42, .05)), 'lamp_rev': ((.6, .6, .6), (1, 1, 1)), 'beacon': ((.95, .42, .02), (1, .45, .04))}
M = {}
for n, q in T.items():
    t = EAL.load_asset('/Game/Tex/T_%s_c' % q[0]) if q[0] else None; M[n] = inst('P_' + n, 'M_CarPart', dict(uv=q[1], metal=q[3], rough=q[4], mottle=q[5] if len(q) > 5 else 0, has_c=1 if t else 0), {'tint': lin(q[2])}, {'t_c': t} if t else {})
for n, (c, g) in L.items(): M[n] = inst('P_' + n, 'M_CarPart', dict(rough=.12, glow=0), {'tint': lin(c), 'glow_color': lin(g)})
M['glass'] = inst('P_glass', 'M_CarGlass', dict(rough=.04, opacity=.42), {'tint': (.004, .005, .006)}); M['glass_f'] = inst('P_glass_f', 'M_CarGlass', dict(rough=.04, opacity=.22), {'tint': (.004, .005, .006)}); M['rain'] = EAL.load_asset('/Game/Mat/M_Rain')
C = json.load(open(D + 'cars.json')); seen = set(); names = []; SM = U.get_editor_subsystem(U.StaticMeshEditorSubsystem)
for p in EAL.list_assets('/Game/Cars'):
    a = EAL.load_asset(p)
    if not isinstance(a, U.StaticMesh): continue
    k = a.get_name().split('_')[0]
    if not C.get(k, {}).get('bike'): continue
    W = []; names.append(a.get_name())
    if k in C and 'paint' not in M.get(k, {}):
        d = C[k]; dr = d['doors'] + [99., 99.]; M[k] = {'paint': inst('Paint_' + k, 'M_CarPaint', {}, {'doors': dr[:4], 'shape': (d['belt'], d['rock'], d['half_width'], d['wheel_radius'] + .075), 'ends': (d['hood'][0], 50., d['axles'][0], d['axles'][1])}, {'t_scr': EAL.load_asset('/Game/Tex/T_smudge_c')})}
    for s in a.static_materials: n = str(s.material_slot_name); W.append(M[k]['paint'] if n == 'paint' else M.get(n)); seen.add(n) if n not in M and n != 'paint' else None
    U.DHTools.dress(a, W, False)
    if a.get_name().endswith(('_body', '_wheel', '_wheel2')) and SM.get_lod_count(a) < 3: # coarser far away
        o = U.StaticMeshReductionOptions(); o.auto_compute_lod_screen_size = False; o.reduction_settings = [U.StaticMeshReductionSettings(q, z) for q, z in ((1., 1.), (.4, .28), (.12, .1))]; SM.set_lods(a, o)
EAL.save_directory('/Game/Cars', False, True); R = {'meshes': names, 'unknown parts': sorted(seen), 's': round(time.time() - t0)}
