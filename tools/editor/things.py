# The loose things Nick can carry, under names of their own. Run after city_dress.py.
import unreal as U
E = U.EditorAssetLibrary; I = {'trashbag': 'C_0077', 'crate': 'C_0087', 'box': 'C_0089', 'tyre': 'C_0090', 'plastic': 'C_0091', 'handtruck': 'C_0874'}
for n, s in I.items():
    if E.does_asset_exist('/Game/Things/' + n): E.delete_asset('/Game/Things/' + n)
    a = E.duplicate_asset('/Game/City/' + s, '/Game/Things/' + n); b = a.get_editor_property('body_setup')
    U.get_editor_subsystem(U.StaticMeshEditorSubsystem).add_simple_collisions(a, U.ScriptCollisionShapeType.BOX); E.save_loaded_asset(a, False)
R = E.list_assets('/Game/Things')
