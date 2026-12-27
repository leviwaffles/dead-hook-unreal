import unreal as U
R = {}
for i in range(10):
    m = U.EditorAssetLibrary.load_asset('/Game/City/C_%04d' % i); R[i] = [s.material_interface.get_name() for s in m.static_materials], str(m.get_bounding_box())[:160]
