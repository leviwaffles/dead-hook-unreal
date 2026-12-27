# Lay out the street: chunks, copies, lights, decals, air. Run inside the editor.
import unreal as U, json, math
D = U.Paths.convert_relative_path_to_full(U.Paths.project_dir()) + '.cache/import/'; P = json.load(open(D + 'place.json')); EAL = U.EditorAssetLibrary; ML = U.MathLibrary
LES = U.get_editor_subsystem(U.LevelEditorSubsystem); EAS = U.get_editor_subsystem(U.EditorActorSubsystem)
MAP = '/Game/Maps/Mercer'
if EAL.does_asset_exist(MAP): LES.load_level(MAP); EAS.destroy_actors([a for a in EAS.get_all_level_actors() if not isinstance(a, (U.WorldSettings, U.Brush))])
else: LES.new_level(MAP)
lin = lambda c: [(x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4) for x in c[:3]]
v = lambda a: U.Vector(a[0], a[2], a[1])
def xf(m):
    x, y, z = v(m[0:3]), v(m[6:9]), v(m[3:6]); s = [x.length(), y.length(), z.length()]
    if x.cross(y).dot(z) < 0: s[0] = -s[0]; x = x * -1.
    o = v(m[9:12]); return U.Transform(location=o * 100., rotation=ML.make_rotation_from_axes(x.normal(), y.normal(), z.normal()), scale=U.Vector(*s))
# materials straight on the meshes
import time; t0 = time.time(); inst = {}; changed = 0; mesh = {}; bad = 0; none = EAL.load_asset('/Game/Mat/M_Std')
for n in {q['mesh'] for q in P['static']} | {q['mesh'] for q in P['multi']}:
    a = EAL.load_asset('/Game/Street/' + n); mesh[n] = a
    if a is None: bad += 1; continue
    want = []
    for sl in a.static_materials:
        k = str(sl.material_slot_name).split('_')[0][1:]
        if k not in inst: p = '/Game/Mat/I/M%s_I' % k; inst[k] = EAL.load_asset(p) if k.isdigit() and EAL.does_asset_exist(p) else none
        want.append(inst[k])
    changed += U.DHTools.dress(a, want, True)
def folder(a, f): a.set_folder_path(f); return a
seen = {}
for q in P['static']:
    if mesh[q['mesh']] is None: continue
    a = folder(EAS.spawn_actor_from_class(U.StaticMeshActor, U.Vector()), 'Street'); a.set_actor_label(q['mesh']); c = a.static_mesh_component; c.set_static_mesh(mesh[q['mesh']]); a.set_actor_transform(xf(q['xf']), False, True)
for j, q in enumerate(P['multi']):
    if mesh[q['mesh']] is None: continue
    R_ = q['rows']; cu = [x for r in R_ for x in (r.get('custom') or [])]; n = len(R_[0].get('custom') or [])
    a = folder(EAS.spawn_actor_from_class(U.DHInstances, U.Vector()), 'Copies'); a.set_actor_label('Copies_%d' % j); a.fill(mesh[q['mesh']], [xf(r['xf']) for r in R_], cu, n, False, n == 0)
K = math.pi; nl = 0; LAMP = 5. # the street lamps carry the scene
for l in P['lights']:
    t = xf(l['xf']); spot = l['type'] == 'SpotLight3D'; col = lin(l['color']); a = folder(EAS.spawn_actor_from_class(U.SpotLight if spot else U.PointLight, t.translation), 'Lights'); c = a.get_component_by_class(U.LocalLightComponent)
    if spot: f = v(l['xf'][6:9]) * -1.; a.set_actor_rotation(ML.make_rot_from_x(f), False); a.set_actor_location(t.translation + f * 45., False, True) # clear of the lamp's own housing
    c.set_mobility(U.ComponentMobility.MOVABLE); m = max(col + [1e-4]); c.set_editor_property('intensity_units', U.LightUnits.CANDELAS); c.set_light_color(U.LinearColor(*[x / m for x in col], 1.), True); c.set_intensity(l['energy'] * K * m * (LAMP if spot else 1.5)); c.set_attenuation_radius(l['range'] * 115.)
    c.set_editor_property('source_radius', 6. if spot else 4.); c.set_editor_property('cast_shadows', bool(l['shadow']) or l['energy'] > 5.); c.set_editor_property('volumetric_scattering_intensity', 1.2 if spot else .5)
    c.set_editor_property('max_draw_distance', 8000. if spot else 6000.); c.set_editor_property('max_distance_fade_range', 1500.)
    if spot: c.set_outer_cone_angle(min(80., l['angle'])); c.set_inner_cone_angle(l['angle'] * .35)
    nl += 1
for d in P['decals']:
    t = xf(d['xf']); n = d['tex']['tex']; a = folder(EAS.spawn_actor_from_class(U.DecalActor, t.translation), 'Decals'); up = v(d['xf'][3:6]) # projects down its own y
    a.set_actor_rotation(ML.make_rot_from_xz(up * -1., v(d['xf'][6:9]) * -1.), False); c = a.decal; s = d['size']; c.set_editor_property('decal_size', U.Vector(s[1] * 50., s[0] * 50., s[2] * 50.)); m = c.create_dynamic_material_instance() if False else None
    c.set_decal_material(EAL.load_asset('/Game/Mat/I/D_' + n)); c.set_editor_property('fade_screen_size', .004)
# air, sky and exposure
fog = folder(EAS.spawn_actor_from_class(U.ExponentialHeightFog, U.Vector(0, 4000, 0)), 'Air'); f = fog.component
for k, x in dict(fog_density=.012, fog_height_falloff=.08, fog_inscattering_luminance=U.LinearColor(.020, .017, .016, 1.), start_distance=0., enable_volumetric_fog=True, volumetric_fog_scattering_distribution=.55, volumetric_fog_extinction_scale=1.6, volumetric_fog_distance=7000., volumetric_fog_albedo=U.Color(r=235, g=238, b=245, a=255)).items():
    try: f.set_editor_property(k, x)
    except Exception as e: print('fog', k, e)
sky = folder(EAS.spawn_actor_from_class(U.SkyLight, U.Vector(0, 4000, 3000)), 'Air'); c = sky.light_component; c.set_mobility(U.ComponentMobility.MOVABLE); c.set_editor_property('source_type', U.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP); c.set_editor_property('cubemap', EAL.load_asset('/Engine/EngineResources/GrayLightTextureCube')); c.set_intensity(.05); c.set_light_color(U.LinearColor(.62, .74, 1., 1.)); c.set_editor_property('lower_hemisphere_is_black', True)
pp = folder(EAS.spawn_actor_from_class(U.PostProcessVolume, U.Vector()), 'Air'); pp.set_editor_property('unbound', True); s = pp.get_editor_property('settings')
def st(**k):
    for a, x in k.items(): s.set_editor_property('override_' + a, True); s.set_editor_property(a, x)
st(auto_exposure_method=U.AutoExposureMethod.AEM_MANUAL, auto_exposure_bias=3.2, auto_exposure_apply_physical_camera_exposure=False, bloom_intensity=.55, bloom_threshold=-1., vignette_intensity=.45, film_grain_intensity=.12, lens_flare_intensity=0., motion_blur_amount=.25, color_saturation=U.Vector4(.94, .94, .94, 1.), color_contrast=U.Vector4(1.06, 1.06, 1.06, 1.), ambient_occlusion_intensity=.6, lumen_max_trace_distance=12000., scene_fringe_intensity=.15)
pp.set_editor_property('settings', s)
CARS = json.load(open(D + 'cars/cars.json')); COL = [(.10, .11, .13), (.32, .30, .26), (.24, .03, .03), (.05, .09, .16), (.38, .37, .34), (.06, .12, .09), (.20, .14, .08), (.02, .02, .025)]
def car(k, at, fwd, col, age, dirt, on=0.):
    a = folder(EAS.spawn_actor_from_class(U.DHCar, U.Vector()), 'Cars'); a.set_actor_label(k); a.configure(k, U.LinearColor(*lin(col), 1.), age, dirt, False); a.set_editor_property('lights_on', on > 0)
    a.place(v(at) * 100., v(fwd)); return a
import random; rr = random.Random(4); near = P['parking']; ks = [k for k in CARS if k not in ('tow', 'interceptor')]
near = [q for q in near if -200 < q[9] < 200 and -46 < q[11] < 126]; rr.shuffle(near); near.sort(key=lambda q: abs(q[9]) + abs(q[11] - 40)); npark = 0
for j, q in enumerate(near):
    if npark < 44 and rr.random() < .6 and not (-31 < q[9] < -14 and q[11] > 40) and not (10 < q[9] < 26 and -46 < q[11] < -34): car(ks[(j * 5 + 1) % len(ks)], q[9:12], [-x for x in q[6:9]], COL[(j * 3) % len(COL)], rr.uniform(.1, .8), rr.uniform(.4, 1.)); npark += 1
tow = car('tow', (-24., 0., 42.6), (1., 0., 0.), (.045, .10, .16), .45, .7, 1.)
if U.EditorAssetLibrary.does_asset_exist('/Game/Cars/raindrops'): r = folder(EAS.spawn_actor_from_class(U.DHRain, U.Vector()), 'Air')
lamps = ['M%s_I' % k for k, m in P['materials'].items() if m['shader'] == 'standard' and (m.get('params') or {}).get('emit') and abs(max(m['params']['albedo'][:3]) - .12) < .001]
if len(lamps) != 6: raise Exception('signal lamps: %s' % lamps)
city = folder(EAS.spawn_actor_from_class(U.DHCity, U.Vector()), 'City'); city.set_editor_property('lamp_names', lamps)
for x, z, w, d in ((-207, 40, 1, 200), (207, 40, 1, 200), (0, -51, 420, 1), (0, 131, 420, 1)): # the edge of this part of town
    b = folder(EAS.spawn_actor_from_class(U.BlockingVolume, U.Vector(x * 100, z * 100, 500)), 'City'); b.set_actor_scale3d(U.Vector(w / 2., d / 2., 10.))
EAS.spawn_actor_from_class(U.PlayerStart, U.Vector(-1000, 3250, 110), U.Rotator(0, 0, 90))
W = U.get_editor_subsystem(U.UnrealEditorSubsystem).get_editor_world(); W.get_world_settings().set_editor_property('default_game_mode', U.DHGameMode)
EAL.save_directory('/Game/Street', True, True); LES.save_current_level()
R = {'dressed': changed, 'seconds': round(time.time() - t0), 'actors': len(EAS.get_all_level_actors()), 'missing meshes': bad, 'lights': nl, 'decals': len(P['decals']), 'parked': npark}
