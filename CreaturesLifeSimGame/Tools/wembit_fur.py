"""Gives the wembit model a shape for longer fur (brief 0153).

Run it in the Unreal editor with the Python and Geometry Scripting plugins on,
after wembit_far.py. It can be run again.

Every hair is one triangle of its own: a short side at the root and a tip. In
the shape "fur_long" every tip is twice as far from its root, but the longest
hairs, on the tail, grow less, or they stand out like spikes. The game uses a
share of it, or less than nothing for shorter fur.
"""
import time
import traceback

import unreal

MODEL = "/Game/Wembit/SK_Wembit"
SHAPE = "fur_long"
FUR = 2  # The number of the fur's material.
MOST = 1.1  # No hair grows by more than this many times the usual length of a hair.
SLENDER = 1.3  # A hair this much longer than it is wide has a tip.


def say(text):
    unreal.log("WEMBIT " + str(text))


def the(kind, results):
    """The result of that kind, among all that a call gives back."""
    return next(r for r in results if isinstance(r, kind))


def add_shape(asset, number):
    lists = unreal.GeometryScript_List
    queries = unreal.GeometryScript_MeshQueries
    level = unreal.GeometryScriptMeshReadLOD()
    level.set_editor_property("lod_type", unreal.GeometryScriptLODType.SOURCE_MODEL)
    level.set_editor_property("lod_index", number)
    mesh = unreal.DynamicMesh()
    unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(asset, mesh, unreal.GeometryScriptCopyMeshFromAssetOptions(), level)

    places = list(lists.convert_vector_list_to_array(the(unreal.GeometryScriptVectorList, queries.get_all_vertex_positions(mesh, False))))
    corners = lists.convert_triangle_list_to_array(the(unreal.GeometryScriptTriangleList, queries.get_all_triangle_indices(mesh, False)))
    parts = lists.convert_index_list_to_array(the(unreal.GeometryScriptIndexList, unreal.GeometryScript_Materials.get_all_triangle_material_i_ds(mesh)))
    middle = sum((p.z for p in places)) / len(places)

    seen = set()
    hairs = blunt = shared = outward = 0
    lengths = []
    tips = []
    longer = list(places)
    for corner, part in zip(corners, parts):
        if part != FUR:
            continue
        hairs += 1
        ids = (corner.x, corner.y, corner.z)
        if seen.intersection(ids):
            shared += 1
            continue
        seen.update(ids)
        sides = [(places[ids[(k + 1) % 3]] - places[ids[(k + 2) % 3]]).length() for k in range(3)]
        tip = sides.index(min(sides))
        root = (places[ids[(tip + 1) % 3]] + places[ids[(tip + 2) % 3]]) / 2.0
        hair = places[ids[tip]] - root
        if hair.length() < SLENDER * sides[tip]:
            blunt += 1
            continue
        tips.append((ids[tip], hair))
        lengths.append(hair.length())
        outward += 1 if hair.x * root.x + hair.y * root.y + hair.z * (root.z - middle) > 0.0 else 0
    lengths.sort()
    say("version %d: %d hairs, %d without a tip, %d shared, %d point outward, half are longer than %.2f cm, the longest %.2f" % (
        number, hairs, blunt, shared, outward, lengths[len(lengths) // 2] if lengths else 0.0, lengths[-1] if lengths else 0.0))
    if not lengths:
        return

    most = MOST * lengths[len(lengths) // 2]
    for tip, hair in tips:
        longer[tip] = places[tip] + hair * min(1.0, most / hair.length())

    unreal.GeometryScript_MeshEdits.set_all_mesh_vertex_positions(mesh, lists.convert_array_to_vector_list(longer))
    target = unreal.GeometryScriptMeshWriteLOD()
    target.set_editor_property("lod_index", number)
    options = unreal.GeometryScriptCopyMorphTargetToAssetOptions()
    options.set_editor_property("overwrite_existing_target", True)
    options.set_editor_property("emit_transaction", False)
    say(unreal.GeometryScript_AssetUtils.copy_morph_target_to_skeletal_mesh(mesh, asset, SHAPE, options, target))


def main():
    asset = unreal.load_asset(MODEL)
    system = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
    for number in range(system.get_lod_count(asset)):
        add_shape(asset, number)
    say("shapes %s" % [str(n) for n in asset.get_all_morph_target_names()] if hasattr(asset, "get_all_morph_target_names") else "shapes not listed")
    for number in range(system.get_lod_count(asset)):
        say("version %d: %d vertices, %s" % (number, system.get_num_verts(asset, number), system.get_lod_properties(asset, number).get("ScreenSize")))
    say("saved %s" % unreal.EditorAssetLibrary.save_loaded_asset(asset, False))


START = time.time() + 6


def tick(_):
    if time.time() < START:
        return
    unreal.unregister_slate_post_tick_callback(HANDLE)
    try:
        main()
    except Exception:
        unreal.log_error("WEMBIT " + traceback.format_exc())
    say("FINISHED")
    unreal.SystemLibrary.quit_editor()


HANDLE = unreal.register_slate_post_tick_callback(tick)
