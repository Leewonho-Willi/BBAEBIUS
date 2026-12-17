"""Create the lit, two-sided vertex material on first editor launch."""
import unreal

folder = '/Game/BBAEBIUS/Generated'
name = 'M_ArenaVertex'
assets = unreal.EditorAssetLibrary
if not assets.does_asset_exist(folder + '/' + name):
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, folder, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property('two_sided', True)
    lib = unreal.MaterialEditingLibrary
    color = lib.create_material_expression(mat, unreal.MaterialExpressionVertexColor, -450, 0)
    lib.connect_material_property(color, '', unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(color, 'A', unreal.MaterialProperty.MP_METALLIC)
    lib.recompile_material(mat)
    assets.save_loaded_asset(mat)
