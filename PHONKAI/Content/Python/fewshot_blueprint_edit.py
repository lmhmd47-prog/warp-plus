# PHONK AI — Few-Shot #3 — Blueprint inspection + compile (UE 5.7).
import unreal

asset_sys = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
bp_lib = unreal.BlueprintEditorLibrary

path = '/Game/SomeBlueprint.SomeBlueprint'
bp = asset_sys.load_asset(path)
if bp and isinstance(bp, unreal.Blueprint):
    # Inspect and log function names
    for fn in bp_lib.get_functions_for_blueprint(bp):
        unreal.log(f'  function: {fn}')
    # Compile and save
    bp_lib.compile_blueprint(bp)
    asset_sys.save_loaded_asset(bp)
