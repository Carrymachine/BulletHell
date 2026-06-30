#!/usr/bin/env python3
"""
Blender backend for Auto Manny Rig MVP.

Usage from Blender:
  blender --background --python auto_manny_rig_blender.py -- target.fbx reference_manny.fbx output.fbx report.json

This backend does not invent a Manny-like skeleton. It imports a reference UE
mannequin Skeletal Mesh FBX, keeps that armature hierarchy and bone names, fits
the reference armature to the target Static Mesh bounds, binds the target mesh
with automatic weights, and exports a Skeletal FBX for Unreal to import against
the original reference USkeleton.
"""

import json
import os
import sys
import traceback
from typing import Dict, Iterable, List, Tuple

import bpy
from mathutils import Vector


def parse_args() -> Tuple[str, str, str, str]:
    if "--" not in sys.argv:
        raise ValueError("Expected arguments after '--': target_fbx reference_fbx output_fbx report_json")

    args = sys.argv[sys.argv.index("--") + 1 :]
    if len(args) != 4:
        raise ValueError("Expected exactly 4 args: target_fbx reference_fbx output_fbx report_json")

    return args[0], args[1], args[2], args[3]


def clear_scene() -> None:
    bpy.ops.object.mode_set(mode="OBJECT") if bpy.ops.object.mode_set.poll() else None
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete()


def import_fbx(path: str) -> List[bpy.types.Object]:
    before = set(bpy.context.scene.objects)
    bpy.ops.import_scene.fbx(filepath=path)
    after = set(bpy.context.scene.objects)
    return list(after - before)


def mesh_objects(objects: Iterable[bpy.types.Object]) -> List[bpy.types.Object]:
    return [obj for obj in objects if obj.type == "MESH"]


def armature_objects(objects: Iterable[bpy.types.Object]) -> List[bpy.types.Object]:
    return [obj for obj in objects if obj.type == "ARMATURE"]


def delete_objects(objects: Iterable[bpy.types.Object]) -> None:
    bpy.ops.object.mode_set(mode="OBJECT") if bpy.ops.object.mode_set.poll() else None
    bpy.ops.object.select_all(action="DESELECT")
    for obj in objects:
        obj.select_set(True)
    bpy.ops.object.delete()


def join_target_meshes(meshes: List[bpy.types.Object], output_name: str) -> bpy.types.Object:
    if not meshes:
        raise RuntimeError("Target FBX contains no mesh objects.")

    bpy.ops.object.mode_set(mode="OBJECT") if bpy.ops.object.mode_set.poll() else None
    bpy.ops.object.select_all(action="DESELECT")

    for obj in meshes:
        obj.select_set(True)

    bpy.context.view_layer.objects.active = meshes[0]
    if len(meshes) > 1:
        bpy.ops.object.join()

    mesh_obj = bpy.context.view_layer.objects.active
    mesh_obj.name = output_name
    mesh_obj.data.name = f"{output_name}_Mesh"
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

    for group in list(mesh_obj.vertex_groups):
        mesh_obj.vertex_groups.remove(group)

    return mesh_obj


def object_bounds_world(objects: Iterable[bpy.types.Object]) -> Tuple[Vector, Vector]:
    mins = Vector((float("inf"), float("inf"), float("inf")))
    maxs = Vector((float("-inf"), float("-inf"), float("-inf")))

    for obj in objects:
        for corner in obj.bound_box:
            world = obj.matrix_world @ Vector(corner)
            mins.x = min(mins.x, world.x)
            mins.y = min(mins.y, world.y)
            mins.z = min(mins.z, world.z)
            maxs.x = max(maxs.x, world.x)
            maxs.y = max(maxs.y, world.y)
            maxs.z = max(maxs.z, world.z)

    if mins.x == float("inf"):
        raise RuntimeError("Cannot compute bounds for an empty object list.")

    return mins, maxs


def apply_object_transform(obj: bpy.types.Object) -> None:
    bpy.ops.object.mode_set(mode="OBJECT") if bpy.ops.object.mode_set.poll() else None
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)


def deform_bone_names(armature: bpy.types.Object) -> List[str]:
    names = [bone.name for bone in armature.data.bones if bone.use_deform]
    return names if names else [bone.name for bone in armature.data.bones]


def edit_bone_bounds(armature: bpy.types.Object, preferred_names: List[str]) -> Tuple[Vector, Vector]:
    edit_bones = armature.data.edit_bones
    names = [name for name in preferred_names if name in edit_bones]
    if not names:
        names = [bone.name for bone in edit_bones]

    mins = Vector((float("inf"), float("inf"), float("inf")))
    maxs = Vector((float("-inf"), float("-inf"), float("-inf")))

    for name in names:
        bone = edit_bones[name]
        for point in (bone.head, bone.tail):
            mins.x = min(mins.x, point.x)
            mins.y = min(mins.y, point.y)
            mins.z = min(mins.z, point.z)
            maxs.x = max(maxs.x, point.x)
            maxs.y = max(maxs.y, point.y)
            maxs.z = max(maxs.z, point.z)

    return mins, maxs


def fit_reference_armature_to_target(
    armature: bpy.types.Object,
    target_mesh: bpy.types.Object,
) -> Dict[str, object]:
    apply_object_transform(armature)

    target_min, target_max = object_bounds_world([target_mesh])
    target_size = target_max - target_min
    target_floor_center = Vector(((target_min.x + target_max.x) * 0.5, (target_min.y + target_max.y) * 0.5, target_min.z))

    preferred_names = deform_bone_names(armature)

    bpy.context.view_layer.objects.active = armature
    armature.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")

    ref_min, ref_max = edit_bone_bounds(armature, preferred_names)
    ref_size = ref_max - ref_min
    ref_height = max(ref_size.z, 0.0001)
    target_height = max(target_size.z, 0.0001)
    uniform_scale = target_height / ref_height
    ref_floor_center = Vector(((ref_min.x + ref_max.x) * 0.5, (ref_min.y + ref_max.y) * 0.5, ref_min.z))

    original_points = {
        bone.name: (bone.head.copy(), bone.tail.copy())
        for bone in armature.data.edit_bones
    }

    for bone in armature.data.edit_bones:
        bone.use_connect = False

    for bone in armature.data.edit_bones:
        original_head, original_tail = original_points[bone.name]
        bone.head = ((original_head - ref_floor_center) * uniform_scale) + target_floor_center
        bone.tail = ((original_tail - ref_floor_center) * uniform_scale) + target_floor_center

    fitted_min, fitted_max = edit_bone_bounds(armature, preferred_names)
    bpy.ops.object.mode_set(mode="OBJECT")

    return {
        "target_bounds_min": list(target_min),
        "target_bounds_max": list(target_max),
        "reference_bounds_min": list(ref_min),
        "reference_bounds_max": list(ref_max),
        "fitted_reference_bounds_min": list(fitted_min),
        "fitted_reference_bounds_max": list(fitted_max),
        "uniform_scale": uniform_scale,
        "deform_bone_count": len(preferred_names),
    }


def try_automatic_weights(mesh_obj: bpy.types.Object, armature: bpy.types.Object) -> Tuple[bool, str]:
    bpy.ops.object.mode_set(mode="OBJECT") if bpy.ops.object.mode_set.poll() else None
    bpy.ops.object.select_all(action="DESELECT")
    mesh_obj.select_set(True)
    armature.select_set(True)
    bpy.context.view_layer.objects.active = armature

    try:
        bpy.ops.object.parent_set(type="ARMATURE_AUTO")
        return True, "automatic_weights"
    except Exception as exc:
        return False, str(exc)


def point_segment_distance(point: Vector, a: Vector, b: Vector) -> float:
    ab = b - a
    length_sq = ab.length_squared
    if length_sq <= 1.0e-12:
        return (point - a).length
    t = max(0.0, min(1.0, (point - a).dot(ab) / length_sq))
    closest = a + ab * t
    return (point - closest).length


def fallback_nearest_bone_weights(mesh_obj: bpy.types.Object, armature: bpy.types.Object) -> str:
    mesh_obj.parent = armature
    modifier = mesh_obj.modifiers.new(name="AutoMannyRig", type="ARMATURE")
    modifier.object = armature

    deform_specs = []
    for bone in armature.data.bones:
        if not bone.use_deform:
            continue
        head = armature.matrix_world @ bone.head_local
        tail = armature.matrix_world @ bone.tail_local
        deform_specs.append((bone.name, head, tail))

    if not deform_specs:
        for bone in armature.data.bones:
            head = armature.matrix_world @ bone.head_local
            tail = armature.matrix_world @ bone.tail_local
            deform_specs.append((bone.name, head, tail))

    for bone_name, _, _ in deform_specs:
        if bone_name not in mesh_obj.vertex_groups:
            mesh_obj.vertex_groups.new(name=bone_name)

    max_influences = 4
    epsilon = 0.0001

    for vertex in mesh_obj.data.vertices:
        position = mesh_obj.matrix_world @ vertex.co
        distances = []
        for bone_name, head, tail in deform_specs:
            distances.append((point_segment_distance(position, head, tail), bone_name))

        distances.sort(key=lambda item: item[0])
        nearest = distances[:max_influences]
        raw_weights = [(1.0 / ((distance + epsilon) ** 2), bone_name) for distance, bone_name in nearest]
        total = sum(weight for weight, _ in raw_weights) or 1.0

        for weight, bone_name in raw_weights:
            mesh_obj.vertex_groups[bone_name].add([vertex.index], weight / total, "ADD")

    return "nearest_bone_fallback"


def write_report(path: str, report: Dict[str, object]) -> None:
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(report, handle, indent=2)


def export_rigged_fbx(output_fbx: str, mesh_obj: bpy.types.Object, armature: bpy.types.Object) -> None:
    os.makedirs(os.path.dirname(output_fbx), exist_ok=True)

    bpy.ops.object.mode_set(mode="OBJECT") if bpy.ops.object.mode_set.poll() else None
    bpy.ops.object.select_all(action="DESELECT")
    mesh_obj.select_set(True)
    armature.select_set(True)
    bpy.context.view_layer.objects.active = armature

    bpy.ops.export_scene.fbx(
        filepath=output_fbx,
        use_selection=True,
        object_types={"ARMATURE", "MESH"},
        add_leaf_bones=False,
        bake_anim=False,
        use_armature_deform_only=False,
        apply_unit_scale=True,
        global_scale=1.0,
        axis_forward="-Z",
        axis_up="Y",
        mesh_smooth_type="FACE",
    )


def main() -> int:
    target_fbx, reference_fbx, output_fbx, report_json = parse_args()
    base_name = os.path.splitext(os.path.basename(output_fbx))[0]

    report: Dict[str, object] = {
        "target_fbx": target_fbx,
        "reference_fbx": reference_fbx,
        "output_fbx": output_fbx,
        "status": "started",
        "warnings": [],
    }

    try:
        clear_scene()

        target_objects = import_fbx(target_fbx)
        target_mesh = join_target_meshes(mesh_objects(target_objects), base_name)

        reference_objects = import_fbx(reference_fbx)
        armatures = armature_objects(reference_objects)
        if not armatures:
            raise RuntimeError("Reference FBX contains no armature. Export a UE Manny/Quinn Skeletal Mesh as the reference.")

        reference_armature = armatures[0]
        original_armature_name = reference_armature.name
        reference_armature.name = "Armature"
        reference_armature.data.name = f"{base_name}_ReferenceSkeleton"

        reference_meshes = [obj for obj in mesh_objects(reference_objects) if obj != target_mesh]
        if reference_meshes:
            delete_objects(reference_meshes)

        fit_report = fit_reference_armature_to_target(reference_armature, target_mesh)

        auto_ok, auto_message = try_automatic_weights(target_mesh, reference_armature)
        if auto_ok:
            weighting_method = "automatic_weights"
        else:
            report["warnings"].append(f"Automatic weights failed; using fallback. Blender said: {auto_message}")
            weighting_method = fallback_nearest_bone_weights(target_mesh, reference_armature)

        export_rigged_fbx(output_fbx, target_mesh, reference_armature)

        report.update(
            {
                "status": "succeeded",
                "skeleton_profile": "ue_reference_armature",
                "weighting_method": weighting_method,
                "reference_armature_object_name": original_armature_name,
                "export_armature_object_name": reference_armature.name,
                "bone_count": len(reference_armature.data.bones),
                "bone_names_sample": [bone.name for bone in list(reference_armature.data.bones)[:24]],
                "fit": fit_report,
            }
        )
        write_report(report_json, report)
        print(json.dumps(report, indent=2))
        return 0

    except Exception as exc:
        report["status"] = "failed"
        report["error"] = str(exc)
        report["traceback"] = traceback.format_exc()
        write_report(report_json, report)
        print(report["traceback"], file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
