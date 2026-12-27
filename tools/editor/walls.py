# the shops and the bank inside: plaster on the walls instead of the ruined wall that is seen through windows
import unreal as U
EAL = U.EditorAssetLibrary; MEL = U.MaterialEditingLibrary; T = lambda q: next((EAL.load_asset(p + 'T_plaster_' + q) for p in ('/Game/Tex/', '/Game/Tex/City/', '/Game/Mat/Tex/') if EAL.does_asset_exist(p + 'T_plaster_' + q)), None) or EAL.load_asset(next(a for a in EAL.list_assets('/Game', True) if a.split('.')[-1] == 'T_plaster_' + q))
for k in (20, 213, 216, 220, 578):
    i = EAL.load_asset('/Game/Mat/I/K%d' % k); MEL.set_material_instance_scalar_parameter_value(i, 'scale', 2.2)
    for a in 'cnr': MEL.set_material_instance_texture_parameter_value(i, 't_' + a, T(a))
    MEL.update_material_instance(i); EAL.save_loaded_asset(i, False)
for k in (1025, 1028, 1097, 1099, 1096):  # upstairs: the panels lie in the plane of the bricks behind them, so bring them out by two centimetres
    i = EAL.load_asset('/Game/Mat/I/K%d' % k)
    if i: MEL.set_material_instance_scalar_parameter_value(i, 'push', 2.); MEL.update_material_instance(i); EAL.save_loaded_asset(i, False)
R = 'walls done'
