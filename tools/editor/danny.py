# Danny in his old colours: the blue-grey denim jacket, natural skin. Run inside the editor.
import unreal
src = open(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/editor/mats.py', encoding='utf8').read(); ARGS = ['none']
exec(src[:src.index("\nM = {")]); cloth(); R = []
for n, tint, rough in (('body', (.50, .56, .72), .8), ('head', (.52, .50, .50), .72)):
    j = EAL.load_asset('/Game/People/Mat/C_Male_Adult_12_m007_' + n); MEL.set_material_instance_scalar_parameter_value(j, 'desat', .35); MEL.set_material_instance_scalar_parameter_value(j, 'rough', rough); MEL.set_material_instance_vector_parameter_value(j, 'tint', U.LinearColor(*tint, 1.)); MEL.update_material_instance(j); EAL.save_loaded_asset(j); R.append([n, MEL.get_material_instance_scalar_parameter_value(j, 'desat')])
EAL.save_asset('/Game/Mat/M_Cloth')
