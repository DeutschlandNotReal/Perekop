#include <PK/Render/window.hpp>
#include <PK/Physics/body.hpp>
#include <PK/tick.hpp>
#include <PK/Math/format.hpp>

#include "./movecam.hpp"
using namespace pk;

constexpr f32 maxpitch{radians(85.f)};

void PKG::MovableCamera::connect(Window& win) noexcept{
    win.camera = this;
    this->win = &win;
    vec3 euler = t.getEulerAngles();
    pitch = euler.x; yaw = euler.y;

    win.mouse.onPress.bind([&](Mouse::Key key){
        if (key == Mouse::Key::right) win.mouse.lock();
    });


    win.mouse.onRelease.bind([&](Mouse::Key key){
        if (key == Mouse::Key::right) win.mouse.unlock();
    }); 

    win.mouse.onScroll.bind([&](auto x){
        t += t.localvec({0, 0, -x});
    });

    win.mouse.onMove.bind([&](vec2 delta){
        if (!win.mouse.held(Mouse::Key::right)) return;

        vec2 size = win.getSize();
        if (size.x <= 0.f || size.y <= 0.f) return;

        delta /= size;
        f32 rfov = radians(fov());
        f32 yfov = rfov * size.x / size.y;

        pitch = clamp(pitch - delta.y * yfov, -maxpitch, maxpitch);
        yaw -= delta.x * rfov;
    });
}

void PKG::MovableCamera::step(f32 dt) noexcept {
    if (!win) return;
    vec3 delta{0};

    Input& input = win->input;
    if (input.held('S')) delta += vec3{0,0,1};
    if (input.held('W')) delta -= vec3{0,0,1};
    if (input.held('D')) delta += vec3{1,0,0};
    if (input.held('A')) delta -= vec3{1,0,0};
    if (input.held('E')) delta += vec3{0,1,0};
    if (input.held('Q')) delta -= vec3{0,1,0};

    if (dot(delta, delta) > 0.f) success(std::format("Cam moved {:.2f}", delta));
    t += t.localvec({delta * dt * 15.f});
};