#pragma once

class SceneObject;

// The object a ray hit, and how far along the ray it was hit.
struct ray_hit
{
    SceneObject* object   { };
    float        distance { };
};
