# Skylights and the pier's counter window: lit panes, not lamps
import unreal as U
MEL = U.MaterialEditingLibrary; EAL = U.EditorAssetLibrary; R = {}
for n, e in (('K155', .12), ('K840', .15)):
    i = EAL.load_asset('/Game/Mat/I/' + n); R[n] = MEL.get_material_instance_scalar_parameter_value(i, 'energy'); MEL.set_material_instance_scalar_parameter_value(i, 'energy', e); MEL.set_material_instance_vector_parameter_value(i, 'albedo', U.LinearColor(.02, .016, .01, 1.)); MEL.update_material_instance(i); EAL.save_loaded_asset(i, False)
