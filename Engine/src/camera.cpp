#include <PK/Render/Camera.hpp>
#include <PK/Render/window.hpp>
#include <PK/context.hpp>
using namespace pk;

mat4 Camera::view() const noexcept { return t.inverse(); }

mat4 Camera::projection() const noexcept {
    f32 rdepth = -1.f / ( max - min );
    f32 cotfov = 1.f / tfov;
    vec2 size = Perekop::window.getSize();
    return {
        {cotfov * size.y / size.x, 0, 0, 0},
        {0, cotfov, 0, 0},
        {0, 0, (min + max) * rdepth, -1},
        {0, 0, (2 * min * max) * rdepth, 0}
    };
}

/*
vec3 pk::worldspace(vec3 v, const Camera& cam) noexcept {
    f32 ztan = v.z * cam.tanFov();
    vec2 size = Window::main.size();

    v.x = (1.f - 2.f * v.x) * ztan * size.x / size.y;
    v.y = (1.f - 2.f * v.y) * ztan;

    return worldspace(-v, cam.pose);
}

vec3 pk::localspace(vec3 v, const Camera& cam) noexcept {
    v = localspace(v, cam.pose);
    f32 cotinvz = .5f / (v.z * -cam.tanFov());
    vec2 size = Window::main.size();

    v.x = .5f + v.x * cotinvz * size.y / size.x;
    v.y = .5f + v.y * cotinvz;

    return -v;
}
    */