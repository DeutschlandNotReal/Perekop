#pragma once
#include <PK/Physics/AABB.hpp>

#include <glm/gtc/matrix_transform.hpp>

namespace pk {
    class Camera {
        protected:
            f32 tfov, degfov;
        public:
            Transform t;
            f32 min{.1f}, max{2000.f};
  
            f32 fov() const noexcept { return degfov; }
            f32 tanFov() const noexcept { return tfov; }
 
            void fov(f32 newfov) noexcept {
                tfov = tan(radians((degfov = newfov) * .5f));
            }

            Camera() noexcept { fov(70.f); }

            mat4 view() const noexcept;
            mat4 projection() const noexcept;
            mat4 VP() const noexcept { return projection() * view(); }

            vec3 worldpnt(vec3 clip) const noexcept;
            vec3 localpnt(vec3) const noexcept; 
    };
}