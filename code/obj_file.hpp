#pragma once

#include "geometry.hpp"
#include "text_file.hpp"

// A Wavefront OBJ model, read into one Geometry per material. Throws with the file name and line number if the
// file is malformed.
//
// It reads positions (v), normals (vn) and faces (f) in any of the forms v, v/vt, v//vn and v/vt/vn, with
// positive or negative (counted back from the end) indices. Faces with more than 3 corners are split into
// triangles, which works for convex faces. If corners have no normal, smooth normals are made from the faces
// around them. usemtl picks the material for the faces that follow, and mtllib names the MTL files that hold
// the materials. Texture coordinates, groups and objects are skipped for now.
class ObjFile
{
public:
    // The faces that use one material, in the order the materials first appear.
    struct part
    {
        // Empty for faces that come before any usemtl.
        std::string material_name;
        Geometry    geometry;
    };

    explicit ObjFile(const TextFile& file);

    [[nodiscard]] const std::vector<part>& parts() const;

    // The MTL files named by mtllib, relative to the OBJ file's folder.
    [[nodiscard]] const std::vector<std::filesystem::path>& material_libraries() const;

private:
    std::vector<part>                  m_parts;
    std::vector<std::filesystem::path> m_material_libraries;
};
