# Only the surface for things that move. Run inside the editor.
import unreal
src = open(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/editor/mats.py', encoding='utf8').read(); ARGS = ['none']
exec(src[:src.index("\nM = {")]); m = surface(True); EAL.save_asset('/Game/Mat/M_SurfaceAlong'); R = [m.get_name(), str(MEL.get_statistics(m))[:200]]
