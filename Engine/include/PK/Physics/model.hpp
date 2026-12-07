#pragma once
#include <PK/Math/transform.hpp>
#include <PK/Core/set.hpp>
#include <PK/Render/Mesh.hpp>

namespace pk {
    class Body;

    class Model {
        public:
            MeshID meshID;
            SID<Body> bodyID;
           
            Transform t;
            vec3 scale{1};
            AABB bounds;
    };

    using ModelHandle = handle<Model>;
    using ModelID     = SID<Model>;
}