#pragma once
#include <PK/Math/transform.hpp>
#include "./ray.hpp"

namespace pk {
    struct AABB {
        vec3 min{0}, max{0};

        static constexpr AABB fromExtent(vec3 centre, vec3 ext) noexcept {
            return {.min = centre-ext, .max = centre+ext};
        }

        static constexpr AABB fromPoint(vec3 centre) noexcept {
            return {.min = centre, .max = centre};
        }

        static constexpr AABB merge(AABB i, AABB j) noexcept {
            return {.min = glm::min(i.min, j.min), .max = glm::max(i.max, j.max)};
        }

        static constexpr AABB clip(AABB i, AABB j) noexcept {
            return {
                .min = glm::max(i.min, j.min), 
                .max = glm::min(i.max, j.max)
            };
        }

        constexpr bool intersects(AABB j) const noexcept {
            return
                max.x >= j.min.x && min.x <= j.max.x &&
                max.y >= j.min.y && min.y <= j.max.y &&
                max.z >= j.min.z && min.z <= j.max.z;
        }

        constexpr bool intersects(vec3 p) const noexcept {
            return intersects(AABB::fromPoint(p));
        }

        constexpr f32 volume() const noexcept { 
            return (max.x - min.x) * (max.y - min.y) * (max.z - min.z);
        }

        constexpr vec3 getExtent() const noexcept { return .5f * (max-min); }
        constexpr vec3 getCentre() const noexcept { return .5f * (min+max); }

        constexpr AABB transform(Transform space, vec3 scale = vec3{1.f}) const noexcept {
            vec3 ext = abs(scale) * getExtent();
            vec3 cen = getCentre() * scale;

            mat3 R = space;
            ext = abs(R) * ext;
            cen = space.worldpnt(cen);

            return AABB::fromExtent(cen, ext);
        }

        constexpr float raycast(const ray &R) const noexcept {
            return raycast(R, rcp(R.dir));
        }

        constexpr float raycast(const ray &R, vec3 invdir) const noexcept {
            f32 enter{-inf}, exit{inf};
 
            if (intersects(R.pos)) 
                return 0.f;
            

            for (u32 axis{0}; axis<3; ++axis) {
                if (R.dir[axis] == 0.f) {
                    if (R.pos[axis] < min[axis] || R.pos[axis] > max[axis]) 
                        return -1.f;
                    else continue;
                }

                f32 t0 = (min[axis] - R.pos[axis]) * invdir[axis];
                f32 t1 = (max[axis] - R.pos[axis]) * invdir[axis];

                enter = glm::max(enter, glm::min(t0, t1));
                exit  = glm::min(exit,  glm::max(t0, t1));

                if (enter > exit) return -inf;
            }

            return enter;
        }
    };
}