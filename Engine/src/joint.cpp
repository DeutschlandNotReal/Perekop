#define PK_INTERNAL
#include "./internal.hpp"

#include <PK/Physics/joint.hpp>

using namespace pk;

void solveJoints(f32 dt) noexcept {
    if (dt <= 0.f) return;

    for (JointHandle& joint : JointHandle::items) {
        BodyHandle* A = joint.A.body;
        BodyHandle* B = joint.B.body;
        if (!A || !B) continue;

        f32 invMass = A->iMass + B->iMass;
        if (invMass <= 0.f) continue;

        f32 weightA = A->iMass / invMass;
        f32 weightB = B->iMass / invMass;

        vec3 pointA = A->t.worldpnt(joint.A.pos);
        vec3 pointB = B->t.worldpnt(joint.B.pos);
        vec3 delta = pointB - pointA;

        if (joint.type == Joint::Form::weld) {
            // makes weld line up
            quat desired = normalize(A->t.rot * joint.relRot);
            quat error = normalize(desired * conjugate(B->t.rot));
            if (error.w < 0.f) error = -error;

            A->t.rot = normalize(slerp(A->t.rot, conjugate(error) * A->t.rot, weightA));
            B->t.rot = normalize(slerp(B->t.rot, error * B->t.rot, weightB));

            pointA = A->t.worldpnt(joint.A.pos);
            pointB = B->t.worldpnt(joint.B.pos);
            delta = pointB - pointA;

            // nudges weld points together
            A->t.pos += delta * weightA;
            B->t.pos -= delta * weightB;

            // makes both move together (newton werent bluffing)
            vec3 relativeAngular = B->avel - A->avel;
            A->avel += relativeAngular * weightA;
            B->avel -= relativeAngular * weightB;

            pointA = A->t.worldpnt(joint.A.pos);
            pointB = B->t.worldpnt(joint.B.pos);
            vec3 relativeVelocity = B->getVelAt(pointB) - A->getVelAt(pointA);
            A->vel += relativeVelocity * weightA;
            B->vel -= relativeVelocity * weightB;
        } else if (joint.type == Joint::Form::spring || joint.type == Joint::Form::rope) {
            f32 distance2 = dot(delta, delta);
            if (joint.type == Joint::Form::rope && distance2 <= joint.length * joint.length) continue;
            if (distance2 <= 1e-12f) continue;

            f32 invDistance = inversesqrt(distance2);
            f32 error = distance2 * invDistance - joint.length;
            // if too long its demurked to be closer
            f32 correction = joint.type == Joint::Form::spring
                ? error * glm::clamp(joint.stiffness * dt * dt, 0.f, .2f)
                : error * .2f;
            vec3 offset = delta * (correction * invDistance);
            A->t.pos += offset * weightA;
            B->t.pos -= offset * weightB;
        }
    }
}
