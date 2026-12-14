#pragma once
#include <PK/Math/transform.hpp>
#include <PK/Core/set.hpp>
#include <PK/Render/mesh.hpp>

namespace pk {
    class Body;

    class Model {
        public:
            MeshID mesh;
            SID<Body> body;
           
            Transform t;
            vec3 scale{1};
            AABB bounds;
    };

    using ModelHandle = handle<Model>;
    using ModelID     = SID<Model>;
}