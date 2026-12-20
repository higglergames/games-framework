#pragma once

#include "geometry.hpp"
#include "mathematics/aabb.hpp"
#include "text_file.hpp"

// A Wavefront OBJ model, read into its objects, each with one Geometry per material. Throws with the file name
// and line number if the file is malformed.
//
// It reads positions (v), normals (vn) and faces (f) in any of the forms v, v/vt, v//vn and v/vt/vn, with
// positive or negative (counted back from the end) indices. Faces with more than 3 corners are split into
// triangles, which works for convex faces. If corners have no normal, smooth normals are made from the object's
// faces around them, whatever their material. o starts a new object. usemtl picks the material for the faces that follow, also in the objects
// after it, and mtllib names the MTL files that hold the materials. Texture coordinates and groups are skipped
// for now.
class ObjFile
{
public:
    // The faces of one object that use one material.
    struct part
    {
        // Empty for faces that come before any usemtl.
        std::string material_name;
        Geometry    geometry;
    };

    // The faces after one o, split into one part per material in the order the materials first appear in it.
    struct object
    {
        // Empty for faces that come before the first o.
        std::string name;

        // The box around the object's faces, in the model's space.
        math::aabb bounds;

        std::vector<part> parts;
    };

    explicit ObjFile(const TextFile& file);

    // The objects with faces, in the order they appear.
    [[nodiscard]] const std::vector<object>& objects() const;

    // The MTL files named by mtllib, relative to the OBJ file's folder.
    [[nodiscard]] const std::vector<std::filesystem::path>& material_libraries() const;

private:
    std::vector<object>                m_objects;
    std::vector<std::filesystem::path> m_material_libraries;
};
