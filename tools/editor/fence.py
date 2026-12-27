import unreal as U
t = U.EditorAssetLibrary.load_asset('/Game/Tex/T_chainlink'); t.set_editor_property('alpha_coverage_thresholds', U.Vector4(0, 0, 0, .33)); t.set_editor_property('do_scale_mips_for_alpha_coverage', True); U.EditorAssetLibrary.save_loaded_asset(t, False); R = 'ok'
