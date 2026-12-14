#pragma once
#include "./number.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

using namespace glm;

namespace pk {
    struct Transform {
        union {
            vec3 pos{0.f};
            struct { f32 x, y, z; };
        };

        quat rot{1,0,0,0};

        Transform() = default;
        Transform(vec3 P) noexcept: pos(P) {}
        Transform(vec3 P, quat R) noexcept: pos(P), rot(R) {}
        Transform(mat3 RM) noexcept: pos(0.f), rot(quat_cast(RM)) {}
        Transform(mat4 M) noexcept: pos(M[3]), rot(quat_cast(M)) {}

        Transform lookAlong(vec3 along, vec3 up={0,1,0}) const noexcept {
            return {pos, quatLookAt(normalize(along), up)};
        }

        Transform lookAt(vec3 at, vec3 up={0,1,0}) const noexcept {
            return lookAlong(at - pos, up);
        }

        Transform mix(Transform j, f32 t) const noexcept {
            return {glm::mix(pos, j.pos, t), glm::lerp(rot, j.rot, t)};
        }

        Transform slerp(Transform j, f32 t) const noexcept {
            return {glm::mix(pos, j.pos, t), glm::slerp(rot, j.rot, t)};
        }

        static Transform fromEulerAngles(vec3 P, vec3 angles) noexcept {
            return {P, angles};
        }

        vec3 getEulerAngles() const noexcept {
            return glm::eulerAngles(rot);
        }

        Transform& operator+=(Transform j) noexcept { pos += j.pos; return *this; }
        Transform& operator-=(Transform j) noexcept { pos -= j.pos; return *this; }
        Transform& operator*=(Transform j) noexcept { pos += rot * j.pos; rot *= j.rot; return *this; }
        Transform& operator*=(quat q) noexcept { rot *= q; return *this; }

        vec3 worldvec(vec3 v) const noexcept { return rot * v; }
        vec3 worldpnt(vec3 p) const noexcept { return (rot * p) + pos; }
        vec3 localvec(vec3 v) const noexcept { return conjugate(rot) * v; }
        vec3 localpnt(vec3 p) const noexcept { return conjugate(rot) * (p - pos); }

        Transform inverse() const noexcept {
            quat inverseRot = conjugate(rot);
            return {inverseRot * -pos, inverseRot};
        }

        operator vec3() const noexcept { return pos; }
        operator quat() const noexcept { return rot; }
        operator mat3() const noexcept { return mat3_cast(rot); }
        operator mat4() const noexcept { mat4 m = mat4_cast(rot); m[3] = vec4{pos, 1.f}; return m; }
    };

    inline Transform operator+(Transform i, Transform j) noexcept { return i += j; }
    inline Transform operator-(Transform i, Transform j) noexcept { return i -= j; }
    inline Transform operator*(Transform i, Transform j) noexcept { return i *= j; }
    inline Transform operator*(Transform i, quat q)     noexcept  { return i *= q; }
}
