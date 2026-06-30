import os

import unreal


SOURCE_EXR = r"C:\Users\jay\Downloads\milkyway_2020_16k.exr"
DESTINATION_PATH = "/Game/Stage/Backgrounds"
TEXTURE_NAME = "T_MilkyWay_2020_16K"
MATERIAL_NAME = "M_StageBackground_Unlit"


def log(message):
    unreal.log(f"[MilkyWayBackgroundSetup] {message}")


def set_property_if_available(asset, property_name, value):
    try:
        asset.set_editor_property(property_name, value)
        return True
    except Exception:
        return False


def import_texture():
    if not os.path.exists(SOURCE_EXR):
        raise RuntimeError(f"Source EXR not found: {SOURCE_EXR}")

    unreal.EditorAssetLibrary.make_directory(DESTINATION_PATH)

    task = unreal.AssetImportTask()
    task.filename = SOURCE_EXR
    task.destination_path = DESTINATION_PATH
    task.destination_name = TEXTURE_NAME
    task.automated = True
    task.replace_existing = True
    task.save = True

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])

    texture_path = f"{DESTINATION_PATH}/{TEXTURE_NAME}.{TEXTURE_NAME}"
    texture = unreal.EditorAssetLibrary.load_asset(texture_path)
    if texture is None:
        raise RuntimeError(f"Texture import failed: {texture_path}")

    set_property_if_available(texture, "srgb", False)
    set_property_if_available(texture, "never_stream", False)
    set_property_if_available(texture, "compression_settings", unreal.TextureCompressionSettings.TC_HDR)
    set_property_if_available(texture, "lod_group", unreal.TextureGroup.TEXTUREGROUP_WORLD)
    set_property_if_available(texture, "mip_gen_settings", unreal.TextureMipGenSettings.TMGS_SHARPEN2)
    set_property_if_available(texture, "max_texture_size", 16384)
    set_property_if_available(texture, "virtual_texture_streaming", True)

    unreal.EditorAssetLibrary.save_loaded_asset(texture)
    log(f"Imported texture: {texture_path}")
    return texture


def create_or_update_material(texture):
    material_asset_path = f"{DESTINATION_PATH}/{MATERIAL_NAME}"
    material_object_path = f"{material_asset_path}.{MATERIAL_NAME}"
    material = None

    if unreal.EditorAssetLibrary.does_asset_exist(material_asset_path):
        material = unreal.EditorAssetLibrary.load_asset(material_object_path)

    if material is None:
        material = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
            MATERIAL_NAME,
            DESTINATION_PATH,
            unreal.Material,
            unreal.MaterialFactoryNew(),
        )

    if material is None:
        raise RuntimeError(f"Material creation failed: {material_object_path}")

    set_property_if_available(material, "two_sided", True)
    set_property_if_available(material, "shading_model", unreal.MaterialShadingModel.MSM_UNLIT)

    unreal.MaterialEditingLibrary.delete_all_material_expressions(material)

    texture_sample = unreal.MaterialEditingLibrary.create_material_expression(
        material,
        unreal.MaterialExpressionTextureSampleParameter2D,
        -600,
        -80,
    )
    texture_sample.set_editor_property("parameter_name", "BackgroundTexture")
    texture_sample.set_editor_property("texture", texture)

    tint = unreal.MaterialEditingLibrary.create_material_expression(
        material,
        unreal.MaterialExpressionVectorParameter,
        -600,
        120,
    )
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor.WHITE)

    exposure = unreal.MaterialEditingLibrary.create_material_expression(
        material,
        unreal.MaterialExpressionScalarParameter,
        -600,
        300,
    )
    exposure.set_editor_property("parameter_name", "Exposure")
    exposure.set_editor_property("default_value", 1.0)

    multiply_tint = unreal.MaterialEditingLibrary.create_material_expression(
        material,
        unreal.MaterialExpressionMultiply,
        -300,
        0,
    )
    multiply_exposure = unreal.MaterialEditingLibrary.create_material_expression(
        material,
        unreal.MaterialExpressionMultiply,
        -100,
        0,
    )

    unreal.MaterialEditingLibrary.connect_material_expressions(texture_sample, "RGB", multiply_tint, "A")
    unreal.MaterialEditingLibrary.connect_material_expressions(tint, "", multiply_tint, "B")
    unreal.MaterialEditingLibrary.connect_material_expressions(multiply_tint, "", multiply_exposure, "A")
    unreal.MaterialEditingLibrary.connect_material_expressions(exposure, "", multiply_exposure, "B")
    unreal.MaterialEditingLibrary.connect_material_property(
        multiply_exposure,
        "",
        unreal.MaterialProperty.MP_EMISSIVE_COLOR,
    )

    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)
    log(f"Created/updated material: {material_object_path}")
    return material


def main():
    texture = import_texture()
    create_or_update_material(texture)
    log("Done. Place AStageBackgroundActor in the level; it will auto-pick the texture/material asset paths.")


if __name__ == "__main__":
    main()
