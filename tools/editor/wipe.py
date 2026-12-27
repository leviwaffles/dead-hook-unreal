# Clear the generated street pieces before a new import: load an empty level first. Run inside the editor.
import unreal as U
U.get_editor_subsystem(U.LevelEditorSubsystem).new_level('/Game/Maps/Empty'); E = U.EditorAssetLibrary; a = len(E.list_assets('/Game/Street')); E.delete_directory('/Game/Street'); R = [a, len(E.list_assets('/Game/Street'))]
