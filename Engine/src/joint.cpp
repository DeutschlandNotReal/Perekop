#define PK_INTERNAL
#include "./internal.hpp"

#include <PK/Physics/joint.hpp>
#include <PK/Math/extra.hpp>
#include <PK/context.hpp>

#include <cmath>

using namespace pk;
using namespace physics;

namespace {
    void applyImpulse(Body& Body, vec3 impulse, vec3 r, mat3 I) noexcept {
        Body.vel  += impulse * Body.iMass;
        Body.avel += I * cross(r, impulse);
    }

    mat3 pointMass(const Body& Body, vec3 r, mat3 invInertia) noexcept {
        mat3 result{Body.iMass};
        for (u32 i{0}; i < 3; i++) {
            vec3 axis{0.f};
            axis[i] = 1.f;
            result[i] += cross(invInertia * cross(r, axis), r);
        }
        return result;
    }
}

void solveJoints(f32 dt) noexcept {
}

