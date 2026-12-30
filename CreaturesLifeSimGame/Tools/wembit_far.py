"""Gives the wembit model two lighter versions for far away (brief 0132).

Run it in the Unreal editor with the Python and Geometry Scripting plugins on.
It always starts from the full model, so it can be run again. The full model
itself is not changed.

Most of the model is fur, and every hair is one triangle of its own. A lighter
version keeps some of the hairs and makes those larger, so the coat stays full.
"""
import time
import traceback

import unreal

MODEL = "/Game/Wembit/SK_Wembit"
FUR = 2  # The number of the fur's material.
# Used below this share of the screen's height; one hair in how many stays; how
# much larger it gets; the triangles left for the body and the face together.
LIGHTER = [(0.13, 3, 1.65, 9000), (0.05, 12, 2.9, 2200)]


def say(text):
    unreal.log("WEMBIT " + str(text))


def the(kind, results):
    """The result of that kind, among all that a call gives back."""
    return next(r for r in results if isinstance(r, kind))


def full_model(asset):
    mesh = unreal.DynamicMesh()
    unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
        asset, mesh, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    return mesh


def fewer_hairs(mesh, one_in, larger):
    lists = unreal.GeometryScript_List
    edits = unreal.GeometryScript_MeshEdits
    materials = unreal.GeometryScript_Materials
    queries = unreal.GeometryScript_MeshQueries

    for other in (0, 1):
        materials.delete_triangles_by_material_id(mesh, other)
    unreal.GeometryScript_MeshRepair.compact_mesh(mesh)
    count = queries.get_num_triangle_i_ds(mesh)
    # Neighbours in the list are neighbours on the body, so every so many is an even choice.
    gone = lists.convert_array_to_index_list([t for t in range(count) if t % one_in], unreal.GeometryScriptIndexType.TRIANGLE)
    edits.delete_triangles_from_mesh(mesh, gone)
    unreal.GeometryScript_MeshRepair.compact_mesh(mesh)

    places = list(lists.convert_vector_list_to_array(the(unreal.GeometryScriptVectorList, queries.get_all_vertex_positions(mesh, False))))
    corners = lists.convert_triangle_list_to_array(the(unreal.GeometryScriptTriangleList, queries.get_all_triangle_indices(mesh, False)))
    seen = set()
    shared = 0
    for corner in corners:
        ids = (corner.x, corner.y, corner.z)
        if seen.intersection(ids):
            shared += 1
            continue
        seen.update(ids)
        middle = (places[ids[0]] + places[ids[1]] + places[ids[2]]) / 3.0
        for i in ids:
            places[i] = middle + (places[i] - middle) * larger
    edits.set_all_mesh_vertex_positions(mesh, lists.convert_array_to_vector_list(places))
    say("hairs %d of %d, not made larger %d" % (len(corners), count, shared))


def main():
    asset = unreal.load_asset(MODEL)
    system = unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
    count = system.get_lod_count(asset)
    if count > 1:
        system.remove_lods(asset, list(range(1, count)))

    for number, (share, one_in, larger, body_triangles) in enumerate(LIGHTER, 1):
        mesh = full_model(asset)
        unreal.GeometryScript_Materials.delete_triangles_by_material_id(mesh, FUR)
        unreal.GeometryScript_MeshSimplification.apply_simplify_to_triangle_count(
            mesh, body_triangles, unreal.GeometryScriptSimplifyMeshOptions())
        hairs = full_model(asset)
        fewer_hairs(hairs, one_in, larger)
        unreal.GeometryScript_MeshEdits.append_mesh(mesh, hairs, unreal.Transform())

        target = unreal.GeometryScriptMeshWriteLOD()
        target.set_editor_property("lod_index", number)
        options = unreal.GeometryScriptCopyMeshToAssetOptions()
        options.set_editor_property("emit_transaction", False)
        say(unreal.GeometryScript_AssetUtils.copy_mesh_to_skeletal_mesh(mesh, asset, options, target))
        system.set_lod_properties(asset, number, {"ScreenSize": "(Default=%f)" % share})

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
