# PHONK AI — Few-Shot #4 — Material authoring w/ Custom HLSL node (UE 5.7).
import unreal

mat_lib = unreal.MaterialEditingLibrary
asset_sys = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)

mat = asset_sys.load_asset('/Game/M_PhonkGeneratedExample')
if mat and isinstance(mat, unreal.Material):
    custom = mat_lib.create_material_expression(mat,
        unreal.MaterialExpressionCustom, -300, 0)
    custom.set_editor_property('description', 'PHONK AI HLSL')
    custom.set_editor_property('code',
        'return pow(saturate(InColor), 1.0/2.2);')
    custom.set_editor_property('output_type',
        unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    mat_lib.recompile_material(mat)
    asset_sys.save_loaded_asset(mat)
