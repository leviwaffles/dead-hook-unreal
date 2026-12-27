# The dog: one skinned body, a collar of its own, plain materials
import unreal as U, os
P0 = U.Paths.convert_relative_path_to_full(U.Paths.project_dir()); F = os.path.abspath(P0 + '../DeadHook/assets/dog/dog.glb').replace('\\', '/'); AT = U.AssetToolsHelpers.get_asset_tools(); EAL = U.EditorAssetLibrary; MEL = U.MaterialEditingLibrary
if not EAL.does_directory_exist('/Game/Dog') or not EAL.list_assets('/Game/Dog'):
    t = U.AssetImportTask(); t.filename = F; t.destination_path = '/Game/Dog'; t.automated = True; t.save = False; t.replace_existing = True; AT.import_asset_tasks([t])
R = [(a, EAL.load_asset(a).get_class().get_name()) for a in EAL.list_assets('/Game/Dog')]
M = '/Game/Dog/M_Dog'
if EAL.does_asset_exist(M): EAL.delete_asset(M)
m = AT.create_asset('M_Dog', '/Game/Dog', U.Material, U.MaterialFactoryNew()); E = lambda c, x, y: MEL.create_material_expression(m, c, x, y)
m.set_editor_property('used_with_skeletal_mesh', True)
tint = E(U.MaterialExpressionVectorParameter, -600, 0); tint.set_editor_property('parameter_name', 'tint'); tint.set_editor_property('default_value', U.LinearColor(1, 1, 1, 1))
vc = E(U.MaterialExpressionVertexColor, -900, 200); sq = E(U.MaterialExpressionMultiply, -700, 200); MEL.connect_material_expressions(vc, '', sq, 'A'); MEL.connect_material_expressions(vc, '', sq, 'B')
one = E(U.MaterialExpressionConstant3Vector, -700, 380); one.set_editor_property('constant', U.LinearColor(1, 1, 1)); fur = E(U.MaterialExpressionScalarParameter, -700, 480); fur.set_editor_property('parameter_name', 'fur'); lp = E(U.MaterialExpressionLinearInterpolate, -480, 300)
MEL.connect_material_expressions(one, '', lp, 'A'); MEL.connect_material_expressions(sq, '', lp, 'B'); MEL.connect_material_expressions(fur, '', lp, 'Alpha')
# hairs: fine grain that sits on the skin
uv = E(U.MaterialExpressionTextureCoordinate, -1200, 600); uv2 = E(U.MaterialExpressionTextureCoordinate, -1200, 700); uv2.set_editor_property('coordinate_index', 1); mk = E(U.MaterialExpressionComponentMask, -1050, 700); mk.set_editor_property('r', True); mk.set_editor_property('g', False); MEL.connect_material_expressions(uv2, '', mk, ''); ap = E(U.MaterialExpressionAppendVector, -900, 640); MEL.connect_material_expressions(uv, '', ap, 'A'); MEL.connect_material_expressions(mk, '', ap, 'B')
no = E(U.MaterialExpressionNoise, -700, 640); no.set_editor_property('scale', 260.); no.set_editor_property('levels', 2); no.set_editor_property('output_min', .45); no.set_editor_property('output_max', 1.35); MEL.connect_material_expressions(ap, '', no, 'Position')
g = E(U.MaterialExpressionLinearInterpolate, -480, 560); g.set_editor_property('const_a', 1.); MEL.connect_material_expressions(no, '', g, 'B'); MEL.connect_material_expressions(fur, '', g, 'Alpha')
a = E(U.MaterialExpressionMultiply, -300, 100); b = E(U.MaterialExpressionMultiply, -150, 100); MEL.connect_material_expressions(tint, '', a, 'A'); MEL.connect_material_expressions(lp, '', a, 'B'); MEL.connect_material_expressions(a, '', b, 'A'); MEL.connect_material_expressions(g, '', b, 'B'); MEL.connect_material_property(b, '', U.MaterialProperty.MP_BASE_COLOR)
ro = E(U.MaterialExpressionScalarParameter, -300, 300); ro.set_editor_property('parameter_name', 'rough'); ro.set_editor_property('default_value', .6); MEL.connect_material_property(ro, '', U.MaterialProperty.MP_ROUGHNESS)
me = E(U.MaterialExpressionScalarParameter, -300, 400); me.set_editor_property('parameter_name', 'metal'); MEL.connect_material_property(me, '', U.MaterialProperty.MP_METALLIC)
MEL.layout_material_expressions(m); MEL.recompile_material(m)
def inst(n, t, r, f=0., k=0.):
    p = '/Game/Dog/I_' + n; j = EAL.load_asset(p) if EAL.does_asset_exist(p) else AT.create_asset('I_' + n, '/Game/Dog', U.MaterialInstanceConstant, U.MaterialInstanceConstantFactoryNew()); MEL.set_material_instance_parent(j, m)
    MEL.set_material_instance_vector_parameter_value(j, 'tint', U.LinearColor(*t, 1)); [MEL.set_material_instance_scalar_parameter_value(j, a, b) for a, b in (('rough', r), ('fur', f), ('metal', k))]; return j
I = dict(fur=inst('fur', (.62, .62, .64), .55, 1.), eye=inst('eye', (.012, .007, .004), .08), tongue=inst('tongue', (.42, .12, .13), .35), tooth=inst('tooth', (.72, .68, .56), .3), collar=inst('collar', (.42, .03, .03), .5), tag=inst('tag', (.72, .62, .35), .25, 0., 1.))
for s in ('dog', 'collar'):
    k = EAL.load_asset('/Game/Dog/dog/SkeletalMeshes/' + s); ms = k.materials
    for i, q in enumerate(ms):
        n = str(q.material_slot_name); q.set_editor_property('material_interface', I.get(n, I['fur'])); ms[i] = q
    k.set_editor_property('materials', ms); R.append([str(q.material_slot_name) for q in ms] + [k.get_bounds().box_extent.to_tuple()])
EAL.save_directory('/Game/Dog', False, True)
