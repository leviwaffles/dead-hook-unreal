# Joints for bodies that fall (DHTools.Limber), for everybody. Run inside the editor.
import unreal
for p in unreal.EditorAssetLibrary.list_assets('/Game/People'):
    if not p.split('.')[0].endswith('_PhysicsAsset'): continue
    n = p.split('.')[0][:-len('_PhysicsAsset')]; m = unreal.load_asset(n)
    if not isinstance(m, unreal.SkeletalMesh): unreal.log_warning('LIMBER no mesh ' + n); continue
    unreal.log_warning('LIMBER %s %d %s' % (n, unreal.DHTools.limber(m), unreal.EditorAssetLibrary.save_asset(p.split('.')[0], False)))
unreal.SystemLibrary.quit_editor()
