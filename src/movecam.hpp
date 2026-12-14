#pragma once
#include <PK/Render/camera.hpp>
#include <PK/context.hpp>

namespace PKG {
    class MovableCamera : public pk::Camera {
        f32 pitch{0};

        public:
            pk::Window* win{nullptr};
   
            void connect(pk::Window&) noexcept;
            void step(f32 dt) noexcept;
    };
} 