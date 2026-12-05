#pragma once

#include "geometry.hpp"
#include "text_file.hpp"

// A Wavefront OBJ model, read into Geometry. Throws with the file name and line number if the file is malformed.
//
// It reads positions (v), normals (vn) and faces (f) in any of the forms v, v/vt, v//vn and v/vt/vn, with
// positive or negative (counted back from the end) indices. Faces with more than 3 corners are split into
// triangles, which works for convex faces. If corners have no normal, smooth normals are made from the faces
// around them. Texture coordinates, groups, objects and materials are skipped for now.
class ObjFile
{
public:
    explicit ObjFile(const TextFile& file);

    [[nodiscard]] const Geometry& geometry() const;

private:
    Geometry m_geometry;
};
