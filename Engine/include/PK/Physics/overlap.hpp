#pragma once
#include "./body.hpp"

namespace pk::physics {
    struct overlapResult { 
        vec3 axis{0.f}; 
        f32 overlap{0.f}; 
        operator vec3() const noexcept { return axis * overlap; }
    };
    
    overlapResult getOverlap(const Body&, const Body&, AABB, AABB) noexcept;
};