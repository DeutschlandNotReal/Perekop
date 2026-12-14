#pragma once
#include "./model.hpp"
#include "./shape.hpp"
#include <PK/Render/mesh.hpp>
#include <PK/Core/set.hpp>

namespace pk { 
    vec3 inverseInertia(span<const Mesh::Vertex> vertices) noexcept;

    class Body {
        public:
            Body() = default;
            Body(const ModelHandle&) noexcept;

            ModelID model;
            vec3 inertia{0.f};
            mat3 worldInertia{0.f};
            bool worldInertiaValid{false};

            Transform t;
            vec3 vel    {0},
                 avel   {0}, 
                 force  {0}, 
                 torque {0};

            f32 iMass{0.f};
            i32 tag{0};

            physics::shapeType shapeType{physics::shapeType::box};
            void impulse(vec3 force, vec3 point = vec3{0.f}) noexcept;
            void applyImpulse(vec3 impulse, vec3 point) noexcept;

            vec4 getRAxis() const noexcept {
                f32 speed = length(avel);
                return {speed > 0.f ? avel / speed : vec3{0.f}, speed};
            }

            vec3 getVelAt(vec3 p) const noexcept {
                return vel + cross(avel, p - t.pos);
            }

            vec3 getInertia() const noexcept { return inertia * iMass; }
            mat3 getWorldInertia() const noexcept;
    };

    using BodyHandle = handle<Body>;
    using BodyID     = SID<Body>;

    vec3 getWeight(vec3 O) noexcept;
}