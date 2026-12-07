#include "./internal.hpp"
#define GLM_ENABLE_EXPERIMENTAL

#include <PK/Physics/overlap.hpp>
#include <PK/Physics/plane.hpp>
#include <PK/Physics/ray.hpp>
#include <PK/Physics/Body.hpp>
#include <PK/Math/extra.hpp>
#include <PK/context.hpp>

#include <limits>
#include <glm/gtx/component_wise.hpp>

using namespace pk;
using namespace pk::physics;

f32 plane::distance(vec3 point) const noexcept {
    return dot(point - pos, nor);
}

vec3 plane::project(vec3 point) const noexcept {
    return point - distance(point) * nor;
}

vec3 pk::getWeight(vec3 o) noexcept {
    return dot(o, o) != 0.f ? normalize(o) * -9.81f : o;
}

void Perekop::stepPhysics(f32 dt) {
    // integrator
    f32 hdt2 = .5f * dt * dt;

    if (Perekop::window.input.held('P')) return;
    for (BodyHandle& body : BodyHandle::items) {
        if (body.iMass > 0.f) {
            vec3 acc = body.force * body.iMass + getWeight(body.t);
            body.vel  += acc * dt;
            body.t += body.vel * dt;

            vec3 dAvel{0.f};
            if (dot(body.torque, body.torque) > 0.f) {
                mat3 R = (mat3) body.t;
                dAvel = R * (body.getInertia() * (body.torque * R)) * dt;
                body.avel += dAvel;
            }

            vec3 w = body.avel - dAvel * .5f;
            f32 a2 = dot(w, w);

            if (a2 > 1e-12f) {
                f32 a = sqrt(a2);
                body.t.rot = normalize(angleAxis(a * dt, w * (1.f / a)) * body.t.rot);
            }

            if (ModelHandle* m = body.modelID.get()) {
                if (m->bodyID != body.getID()) {
                    if (m->bodyID) (m->bodyID.get()->modelID = nullid);

                    m->bodyID = body.getID();
                }

                m->t = body.t;
            } else {
                body.modelID = nullid;
            }
        }

        body.torque = body.force = vec3{0.f};
    }
}