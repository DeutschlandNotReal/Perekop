#pragma once
#include <PK/Math/transform.hpp>
#include <PK/Math/extra.hpp>

namespace pk {
    struct ray { 
        vec3 pos{0.f}, dir{0.f, 0.f, -1.f};

        ray() = default;
        ray(vec3 pos, vec3 dir) noexcept: pos{pos}, dir{dir} {}

        static ray lookAt(vec3 pos, vec3 at) noexcept {
            return {pos, at - pos}; 
        }

        ray worldray(Transform t) const noexcept { 
            return {t.worldpnt(pos), t.worldvec(dir)};
        }

        ray localray(Transform t) const noexcept {
            return {t.localpnt(pos), t.localpnt(dir)};
        }
    };
}