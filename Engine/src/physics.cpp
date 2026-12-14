#include "./internal.hpp"
#define GLM_ENABLE_EXPERIMENTAL

#include <PK/Physics/overlap.hpp>
#include <PK/Physics/collision.hpp>
#include <PK/Physics/plane.hpp>
#include <PK/Physics/ray.hpp>
#include <PK/Physics/body.hpp>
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
    if (Perekop::window.input.held('P')) return;
    constexpr f32 dampingRate{.1f};
    f32 damping = exp(-dampingRate * dt);

    for (BodyHandle& body : BodyHandle::items) {
        body.worldInertiaValid = false;
        if (body.iMass > 0.f) {
            vec3 acc = body.force * body.iMass + getWeight(body.t);
            body.vel  += acc * dt;
            body.vel *= damping;
            body.t += body.vel * dt;

            vec3 dAvel{0.f};
            if (dot(body.torque, body.torque) > 0.f) {
                mat3 R = (mat3) body.t;
                dAvel = R * (body.getInertia() * (body.torque * R)) * dt;
                body.avel += dAvel;
            }

            body.avel *= damping;
            vec3 w = body.avel - dAvel * .5f;
            f32 a2 = dot(w, w);

            if (a2 > 1e-12f) {
                f32 a = sqrt(a2);
                body.t.rot = normalize(angleAxis(a * dt, w * (1.f / a)) * body.t.rot);
            }
        }

        body.torque = body.force = vec3{0.f};
    }

    for (BodyHandle& body : BodyHandle::items) {
        if (ModelHandle* model = body.model) {
            if (model->body != body.id()) {
                if (model->body) model->body->model = nullid;
                model->body = body.id();
            }
            model->t = body.t;
        } else {
            body.model = nullid;
        }
    }

    auto updateBounds = [](ModelID id, AABB& bounds) {
        ModelHandle* model = id;
        if (!model) return false;
        bounds = model->bounds.transform(model->t, model->scale);
        return true;
    };

    // BVH rebuild only when the models changes
    if (Perekop::modelBVH.getItems().size() != ModelHandle::items.size() ||
        !Perekop::modelBVH.refit(updateBounds)) {
        Perekop::modelBVH.construct(
            span<const ModelHandle>{ModelHandle::items.begin(), ModelHandle::items.end()},
            [](const ModelHandle& model) {
                return BVH<ModelID>::item{
                    .value = model.id(),
                    .bounds = model.bounds.transform(model.t, model.scale)
                };
            }
        );
    }

    for (BodyHandle& body : BodyHandle::items) {
        ModelHandle* model = body.model;
        if (!model) continue;

        AABB bounds = model->bounds.transform(model->t, model->scale);
        for (const auto* item : Perekop::modelBVH.query(bounds)) {
            ModelID modelID = item->value;
            if (modelID == body.model) continue;

            ModelHandle* otherModel = modelID;
            if (!otherModel || !otherModel->body) continue;
            BodyHandle* other = otherModel->body;
            if (!other || (u32) body.id() >= (u32) other->id()) continue;
            if (body.tag != 0 && body.tag == other->tag) continue;

            AABB otherBounds = otherModel->bounds.transform(other->t, otherModel->scale);
            physics::collide(body, *other, bounds, otherBounds, dt);
        }
    }

    solveJoints(dt);

    for (BodyHandle& body : BodyHandle::items)
        if (ModelHandle* model = body.model)
            model->t = body.t;
}