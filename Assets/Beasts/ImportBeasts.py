"""BBAEBIUS | UE 5.9 editor-only importer for the bear and lion.

Place the original FBX/PNG files under ArtSource/Beasts in a clean project.
Use a PythonScript commandlet, not a runtime Python component. Neither the
script nor the original files are needed in the packaged game.
"""

import json
import math
import os
from pathlib import Path
import re

import unreal as u


PROJECT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
SOURCE = PROJECT / "ArtSource/Beasts"
OUTPUT = "/Game/BBAEBIUS/Beasts"
REPORT = PROJECT / "Saved/BeastsImport.json"
CHECK_ONLY = os.getenv("BEAST_VERIFY") == "1"
TOOLS = u.AssetToolsHelpers.get_asset_tools()
ASSETS = u.EditorAssetLibrary
MATS = u.MaterialEditingLibrary
MP = u.MaterialProperty
SKELETAL = u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)


def require(flag, message):
    if not flag:
        raise RuntimeError(message)


def edit(obj, **props):
    for key, value in props.items():
        obj.set_editor_property(key, value)
    return obj


def import_one(filename, folder, name, expected, **options):
    require(filename.is_file(), "Missing " + filename.name)
    t = edit(u.AssetImportTask(), filename=str(filename), destination_path=folder,
             destination_name=name, automated=True, save=False,
             replace_existing=False, **options)
    TOOLS.import_asset_tasks([t])
    created = list(t.get_objects())
    found = [asset for asset in created if isinstance(asset, expected)]
    require(len(found) == 1,
            f"Expected one {expected.__name__} from {filename.name}, got {created}")
    return found[0]


def fbx(filename, folder, name, skeleton=None):
    clip = skeleton is not None
    mode = u.FBXImportType.FBXIT_ANIMATION if clip else u.FBXImportType.FBXIT_SKELETAL_MESH
    opts = edit(u.FbxImportUI(), automated_import_should_detect_type=False,
                import_as_skeletal=True, import_mesh=not clip, import_materials=False,
                import_textures=False, import_animations=clip, create_physics_asset=not clip,
                mesh_type_to_import=mode)
    # Blender centimetres, -Y nose and +Z up. Apply the same rotation to the
    # mesh and every clip, not to the actor or the first bone after importing.
    for data in [opts.skeletal_mesh_import_data, opts.anim_sequence_import_data]:
        edit(data, convert_scene=True, force_front_x_axis=False, convert_scene_unit=True,
             import_uniform_scale=1.0, import_rotation=u.Rotator(yaw=-90.0))
    if clip:
        edit(opts, skeleton=skeleton, override_animation_name=name)
        edit(opts.anim_sequence_import_data, use_default_sample_rate=False,
             custom_sample_rate=0, import_bone_tracks=True, import_custom_attribute=False,
             snap_to_closest_frame_boundary=True,
             animation_length=u.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)
    else:
        edit(opts.skeletal_mesh_import_data,
             normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
             vertex_color_import_option=u.VertexColorImportOption.REPLACE)
    return import_one(filename, folder, name, u.AnimSequence if clip else u.SkeletalMesh,
                      factory=u.FbxFactory(), options=opts)


def textures(species, folder):
    result = {}
    for kind in ["BaseColor", "Normal", "ORM"]:
        stem = species + "_" + kind
        fn = SOURCE / (stem + ".png")
        if not fn.is_file():
            continue
        t = import_one(fn, folder, "T_" + stem, u.Texture2D, factory=u.TextureFactory())
        if kind == "Normal":
            edit(t, compression_settings=u.TextureCompressionSettings.TC_NORMALMAP,
                 srgb=False, flip_green_channel=True)
        elif kind == "ORM":
            edit(t, compression_settings=u.TextureCompressionSettings.TC_MASKS, srgb=False)
        else:
            edit(t, compression_settings=u.TextureCompressionSettings.TC_DEFAULT, srgb=True)
        result[kind] = t
    require("BaseColor" in result, f"No {species}_BaseColor.png")
    return result


def material(name, folder, section, tex):
    mat = TOOLS.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    require(mat, "Cannot create " + name)
    glossy = any(key in section.lower() for key in ("eye", "iris", "pupil"))
    fur = any(key in section.lower() for key in ("mane", "fur", "whisk", "hair", "tuft"))
    edit(mat, two_sided=fur, used_with_skeletal_mesh=True)

    def link(cls, y, prop, pin="", **kw):
        expr = edit(MATS.create_material_expression(mat, cls, -540, y), **kw)
        require(MATS.connect_material_property(expr, pin, prop), f"Material wire {name} {prop}")

    sampler = u.MaterialSamplerType
    link(u.MaterialExpressionTextureSample, -320, MP.MP_BASE_COLOR, "RGB",
         texture=tex["BaseColor"], sampler_type=sampler.SAMPLERTYPE_COLOR)
    if "Normal" in tex and not glossy:
        link(u.MaterialExpressionTextureSample, 0, MP.MP_NORMAL, "RGB",
             texture=tex["Normal"], sampler_type=sampler.SAMPLERTYPE_NORMAL)
    if "ORM" in tex and not glossy:
        link(u.MaterialExpressionTextureSample, 320, MP.MP_ROUGHNESS, "G",
             texture=tex["ORM"], sampler_type=sampler.SAMPLERTYPE_MASKS)
    else:
        link(u.MaterialExpressionConstant, 320, MP.MP_ROUGHNESS,
             r=0.18 if glossy else (0.85 if fur else 0.76))
    # Save the graph in the commandlet. The renderer compiles shaders on load.
    return mat


def populate(species, folder, files):
    require(not ASSETS.list_assets(folder, recursive=True),
            f"Already populated {folder}. Import into a clean project or use BEAST_VERIFY=1.")
    mesh = fbx(SOURCE / (species + ".fbx"), folder, "SK_" + species)
    sk = mesh.skeleton
    require(sk, "Missing rig for " + species)
    tex = textures(species, folder)
    slots = list(mesh.materials)
    require(slots, "No material slots in " + species)
    for index, slot in enumerate(slots):
        label = str(slot.material_slot_name)
        name = f"M_{species}_{index:02d}_" + re.sub(r"[^A-Za-z0-9_]", "_", label)
        mat = material(name, folder, label, tex)
        slot.set_editor_property("material_interface", mat)
    mesh.set_editor_property("materials", slots)
    clips = [fbx(fn, folder, "A_" + fn.stem, sk) for fn in files]
    ASSETS.save_directory(folder, only_if_is_dirty=False, recursive=True)
    return mesh, clips


def vec(v):
    return [round(float(x), 5) for x in [v.x, v.y, v.z]]


def verify(mesh, clips, species):
    reference = u.AnimPoseExtensions.get_reference_pose(mesh.skeleton)
    bones = list(reference.get_bone_names())
    names = [str(b) for b in bones]
    require(len(bones) > 1, f"{species} lacks a rig")
    world = u.AnimPoseSpaces.WORLD
    sample = {str(b): vec(reference.get_bone_pose(b, world).translation) for b in bones}
    require("root" in sample and "head" in sample and sample["head"][0] > sample["root"][0],
            f"{species} must face +X from its root")
    bounds = mesh.get_imported_bounds()
    dims = [round(x * 2.0, 3) for x in vec(bounds.box_extent)]
    require(25 < max(dims) < 1000, f"Unexpected dimensions in cm: {dims}")
    require(all(slot.material_interface for slot in mesh.materials), "Unassigned material")
    require(mesh.get_editor_property("physics_asset"), f"{species} has no PhysicsAsset")
    require(all(slot.material_interface.get_editor_property("used_with_skeletal_mesh")
                for slot in mesh.materials), "Material is not set for skeletal rendering")
    for slot in mesh.materials:
        mat = slot.material_interface
        color = MATS.get_material_property_input_node(mat, MP.MP_BASE_COLOR)
        normal = MATS.get_material_property_input_node(mat, MP.MP_NORMAL)
        rough = MATS.get_material_property_input_node(mat, MP.MP_ROUGHNESS)
        require(color and color.get_editor_property("texture").get_editor_property("srgb"),
                f"{mat.get_name()} missing sRGB color")
        if normal:
            nt = normal.get_editor_property("texture")
            require(nt and nt.get_editor_property("flip_green_channel") and
                    not nt.get_editor_property("srgb"), "Expected converted OpenGL normals")
        require(rough, "Missing roughness")
    info = dict(mesh=mesh.get_path_name(), skeleton=mesh.skeleton.get_path_name(),
                bones=len(bones), dimensions_cm=dims, reference_cm=sample,
                vertices=SKELETAL.get_num_verts(mesh, 0),
                sections=SKELETAL.get_num_sections(mesh, 0),
                slots=[str(slot.material_slot_name) for slot in mesh.materials], clips={})
    require(info["vertices"] > 0 and info["sections"] > 0, "No geometry")
    for clip in clips:
        duration = clip.get_play_length()
        require(clip.get_editor_property("skeleton") == mesh.skeleton and duration > 0.0,
                f"Skeleton or duration mismatch in {clip.get_name()}")
        frames = []
        for t in (0.0, .25, .5, .75, 1.):
            pose = clip.get_anim_pose_at_time(duration * t, u.AnimPoseEvaluationOptions())
            require(len(pose.get_bone_names()) == len(names), "Pose is missing bones")
            data = {}
            for b in bones:
                tr = pose.get_bone_pose(b, world)
                values = vec(tr.translation) + vec(tr.rotation) + [round(tr.rotation.w, 5)]
                require(all(map(math.isfinite, values)), f"Invalid transform in {clip.get_name()}")
                data[str(b)] = values
            frames.append(data)
        active = sum(any(frame[b] != frames[0][b] for frame in frames[1:]) for b in names)
        require(active > 0, f"{clip.get_name()} contains no movement")
        require(all(f["head"][0] > f["root"][0] for f in frames),
                f"{clip.get_name()} does not face +X")
        require(max(math.dist(f["root"][:3],sample["root"]) for f in frames) < 1.0,
                f"Unexpected root drift in {clip.get_name()}")
        if clip.get_name().endswith(("_Idle", "_Walk")):
            delta = max(math.dist(frames[0][b][:3], frames[-1][b][:3]) for b in names)
            require(delta < 1.0, f"Loop discontinuity {delta:.2f} cm in {clip.get_name()}")
        info["clips"][clip.get_name()] = dict(seconds=round(duration, 4), active_bones=active,
                                               start_cm={b: v[:3] for b, v in frames[0].items()})
    u.log(f"BEAST {species} {dims} cm, {len(names)} bones, {info['vertices']} vertices, "
          f"{info['slots']}, clips={list(info['clips'])}")
    return info


def run():
    require("5.9." in u.SystemLibrary.get_engine_version(), "UE 5.9 required")
    if not CHECK_ONLY:
        require(not u.SystemLibrary.get_console_variable_bool_value("Interchange.FeatureFlags.Import.FBX"),
                "Set Interchange.FeatureFlags.Import.FBX=False for the import commandlet.")
    report = {}
    for species in ["Bear", "Lion"]:
        folder = OUTPUT + "/" + species
        if CHECK_ONLY:
            objects = [ASSETS.load_asset(p) for p in ASSETS.list_assets(folder, recursive=True)]
            meshes = [o for o in objects if isinstance(o, u.SkeletalMesh)]
            if not meshes:
                continue
            require(len(meshes) == 1, "More than one rig under " + folder)
            mesh = meshes[0]
            clips = [o for o in objects if isinstance(o, u.AnimSequence)]
        else:
            if not (SOURCE / (species + ".fbx")).is_file():
                continue
            files = sorted(SOURCE.glob(species + "_*.fbx"))
            require(files, "Missing animation files for " + species)
            mesh, clips = populate(species, folder, files)
        require(clips, "No clips for " + species)
        report[species] = verify(mesh, clips, species)
    require(report, "No animals found")
    REPORT.parent.mkdir(exist_ok=True, parents=True)
    REPORT.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    u.log("BEAST_CHECK_OK " + ", ".join(report))


run()
