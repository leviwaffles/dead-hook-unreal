import unreal as U
m=U.EditorAssetLibrary.load_asset('/Game/Cars/raindrops'); S=U.get_editor_subsystem(U.StaticMeshEditorSubsystem)
P=__import__('json').load(open(U.Paths.convert_relative_path_to_full(U.Paths.project_dir())+'.cache/import/place.json'))['materials']
R=[S.get_num_uv_channels(m,0), str(m.get_material(0)), m.get_num_triangles(0), str(m.get_bounds()), U.EditorAssetLibrary.load_asset('/Game/People/Nick').materials[0].material_interface.get_name(), sorted({str(q['params'].get('t_c',{}).get('tex')) for q in P.values() if q.get('params') and isinstance(q['params'].get('t_c'),dict)})]
