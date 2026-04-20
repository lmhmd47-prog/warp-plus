# PHONK AI — Few-Shot #1 — UE 5.7 modern subsystems (NOT EditorLevelLibrary)
# Preferred path to Editor actor operations in UE 5.7.
import unreal

actor_sys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
asset_sys = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
level_sys = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

# Enumerate all actors in the current level
all_actors = actor_sys.get_all_level_actors()

# Spawn a StaticMeshActor at origin from a loaded mesh asset
mesh = asset_sys.load_asset('/Engine/BasicShapes/Cube')
if mesh:
    loc = unreal.Vector(0.0, 0.0, 100.0)
    rot = unreal.Rotator(0.0, 0.0, 0.0)
    actor_sys.spawn_actor_from_object(mesh, loc, rot)

# Save the current level (replacement for EditorLevelLibrary.save_current_level)
level_sys.save_current_level()
