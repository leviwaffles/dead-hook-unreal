# The map of the whole city: only the air, the start and the managers; the city itself is put up by ADHTown. Run inside the editor.
import unreal as U, json, math
D = U.Paths.convert_relative_path_to_full(U.Paths.project_dir()) + '.cache/import/'; EAL = U.EditorAssetLibrary; ML = U.MathLibrary
LES = U.get_editor_subsystem(U.LevelEditorSubsystem); EAS = U.get_editor_subsystem(U.EditorActorSubsystem)
MAP = '/Game/Maps/City'
if EAL.does_asset_exist(MAP): LES.load_level(MAP); EAS.destroy_actors([a for a in EAS.get_all_level_actors() if not isinstance(a, (U.WorldSettings, U.Brush))])
else: LES.new_level(MAP)
lin = lambda c: [(x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4) for x in c[:3]]
v = lambda a: U.Vector(a[0], a[2], a[1])
def xf(m):
    x, y, z = v(m[0:3]), v(m[6:9]), v(m[3:6]); s = [x.length(), y.length(), z.length()]
    if x.cross(y).dot(z) < 0: s[0] = -s[0]; x = x * -1.
    o = v(m[9:12]); return U.Transform(location=o * 100., rotation=ML.make_rotation_from_axes(x.normal(), y.normal(), z.normal()), scale=U.Vector(*s))
def folder(a, f): a.set_folder_path(f); return a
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
folder(EAS.spawn_actor_from_class(U.DHRain, U.Vector()), 'Air'); folder(EAS.spawn_actor_from_class(U.DHTown, U.Vector()), 'City'); folder(EAS.spawn_actor_from_class(U.DHCity, U.Vector()), 'City')
EAS.spawn_actor_from_class(U.PlayerStart, U.Vector(1300, -1700, 110), U.Rotator(0, 0, -90))
W = U.get_editor_subsystem(U.UnrealEditorSubsystem).get_editor_world(); W.get_world_settings().set_editor_property('default_game_mode', U.DHGameMode)
LES.save_current_level(); R = {'actors': len(EAS.get_all_level_actors())}
