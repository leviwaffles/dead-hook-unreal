# A mesh with one see-through material in it cannot be drawn by Nanite: the engine shows its rough stand-in instead, with half the triangles gone. Those meshes go without Nanite.
import unreal as U, time
t0 = time.time(); EAL = U.EditorAssetLibrary; SMS = U.get_editor_subsystem(U.StaticMeshEditorSubsystem); n = left = 0; names = []
OK = (U.BlendMode.BLEND_OPAQUE, U.BlendMode.BLEND_MASKED); seen = {}
def clear(mat):
    if not mat: return False
    k = mat.get_path_name()
    if k not in seen:
        b = mat.get_base_material(); seen[k] = b.get_editor_property('blend_mode') not in OK
    return seen[k]
for a in sorted(EAL.list_assets('/Game/City', False)) + sorted(EAL.list_assets('/Game/Street', False)):
    m = U.load_asset(a)
    if not isinstance(m, U.StaticMesh): continue
    s = m.get_editor_property('nanite_settings')
    if not s.enabled or not any(clear(x.material_interface) for x in m.static_materials): continue
    if time.time() - t0 > 60: left += 1; continue
    s.enabled = False; SMS.set_nanite_settings(m, s, True); EAL.save_loaded_asset(m, False); n += 1; names.append(m.get_name())
R = {'done': n, 'left': left, 's': round(time.time() - t0), 'clear': [k.split('.')[-1] for k, v in seen.items() if v][:40], 'names': names[:40]}
