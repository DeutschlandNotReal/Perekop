#include <PK/Physics/collision.hpp>
#include <PK/Physics/overlap.hpp>
#include <PK/Math/extra.hpp>

using namespace pk;
using namespace pk::physics;

namespace {
    f32 effectiveMass(
        const Body& A, const Body& B,
        vec3 rA, vec3 rB, vec3 axis,
        const mat3& inertiaA, const mat3& inertiaB
    ) noexcept {
        vec3 angularA = inertiaA * cross(rA, axis);
        vec3 angularB = inertiaB * cross(rB, axis);
        return A.iMass + B.iMass
            + dot(axis, cross(angularA, rA) + cross(angularB, rB));
    }

    void applyImpulse(
        Body& A, Body& B, vec3 rA, vec3 rB,
        vec3 impulse, const mat3& inertiaA, const mat3& inertiaB
    ) noexcept {
        constexpr f32 maxAngularSpeed{8.f};
        A.vel -= impulse * A.iMass;
        B.vel += impulse * B.iMass;
        A.avel -= inertiaA * cross(rA, impulse);
        B.avel += inertiaB * cross(rB, impulse);

        f32 speed2 = dot(A.avel, A.avel);
        if (speed2 > maxAngularSpeed * maxAngularSpeed)
            A.avel *= maxAngularSpeed * inversesqrt(speed2);

        speed2 = dot(B.avel, B.avel);
        if (speed2 > maxAngularSpeed * maxAngularSpeed)
            B.avel *= maxAngularSpeed * inversesqrt(speed2);
    }
}

overlapResult physics::getOverlap(const Body&, const Body&, AABB boundA, AABB boundB) noexcept {
    vec3 overlap = glm::min(boundA.max, boundB.max) - glm::max(boundA.min, boundB.min);
    if (overlap.x < 0.f || overlap.y < 0.f || overlap.z < 0.f) return {};

    vec3 delta = boundB.getCentre() - boundA.getCentre();
    u32 axis = overlap.y < overlap.x ? 1u : 0u;
    if (overlap.z < overlap[axis]) axis = 2u;

    vec3 normal{0.f};
    normal[axis] = delta[axis] < 0.f ? -1.f : 1.f;
    return {normal, overlap[axis]};
}

void physics::collide(Body& A, Body& B, AABB& boundsA, AABB boundsB, f32) noexcept {
    ModelHandle* modelA = A.model;
    ModelHandle* modelB = B.model;
    if (!modelA || !modelB) return;

    overlapResult overlap = getOverlap(A, B, boundsA, boundsB);
    if (overlap.overlap <= 0.f) return;

    f32 invMass = A.iMass + B.iMass;
    if (invMass <= 0.f) return;

    if (A.shapeType == shapeType::precise || B.shapeType == shapeType::precise) {
        MeshHandle* meshA = modelA->mesh;
        MeshHandle* meshB = modelB->mesh;
        if (!meshA || !meshB) return;
        if (!meshA->intersects(*meshB, A.t, modelA->scale, B.t, modelB->scale))
            return;
    }

    vec3 normal = overlap.axis;
    vec3 contact = (glm::max(boundsA.min, boundsB.min) + glm::min(boundsA.max, boundsB.max)) * .5f;
    vec3 rA = contact - A.t.pos;
    vec3 rB = contact - B.t.pos;

    vec3 relativeVelocity = B.getVelAt(contact) - A.getVelAt(contact);
    f32 normalVelocity = dot(relativeVelocity, normal);
    if (normalVelocity < 0.f) {
        constexpr f32 restitution{.05f};
        constexpr f32 friction{.5f};
        if (!A.worldInertiaValid) {
            A.worldInertia = A.iMass > 0.f ? A.getWorldInertia() : mat3{0.f};
            A.worldInertiaValid = true;
        }
        if (!B.worldInertiaValid) {
            B.worldInertia = B.iMass > 0.f ? B.getWorldInertia() : mat3{0.f};
            B.worldInertiaValid = true;
        }

        f32 denominator = effectiveMass(A, B, rA, rB, normal, A.worldInertia, B.worldInertia);
        if (denominator > 1e-8f) {
            f32 normalImpulse = -(1.f + restitution) * normalVelocity / denominator;
            applyImpulse(A, B, rA, rB, normal * normalImpulse, A.worldInertia, B.worldInertia);

            relativeVelocity = B.getVelAt(contact) - A.getVelAt(contact);
            vec3 tangent = relativeVelocity - normal * dot(relativeVelocity, normal);
            f32 tangentLength2 = dot(tangent, tangent);
            if (tangentLength2 > 1e-8f) {
                tangent *= inversesqrt(tangentLength2);
                denominator = effectiveMass(A, B, rA, rB, tangent, A.worldInertia, B.worldInertia);
                if (denominator > 1e-8f) {
                    f32 tangentImpulse = -dot(relativeVelocity, tangent) / denominator;
                    tangentImpulse = glm::clamp(tangentImpulse, -friction * normalImpulse, friction * normalImpulse);
                    applyImpulse(A, B, rA, rB, tangent * tangentImpulse, A.worldInertia, B.worldInertia);
                }
            }
        }
    }

    f32 correction = overlap.overlap * .8f / invMass;
    A.t.pos -= normal * correction * A.iMass;
    B.t.pos += normal * correction * B.iMass;
    if (correction > 0.f)
        boundsA = modelA->bounds.transform(A.t, modelA->scale);
}