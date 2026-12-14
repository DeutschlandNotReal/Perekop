#pragma once
#include "./body.hpp"
#include <PK/Core/array.hpp>

namespace pk {
    enum class BoundType { none, radial, AABB, OOB, precise };

    namespace physics {
        void collide(Body&, Body&, AABB&, AABB, f32) noexcept;
    }
}