#include <PK/Render/window.hpp>
#include <PK/Physics/body.hpp>
#include <PK/tick.hpp>
#include <PK/Math/format.hpp>

#include "./movecam.hpp"
using namespace pk;

constexpr f32 maxpitch{radians(85.f)};
constexpr f32 mouseSensitivity{radians(.12f)};
constexpr f32 moveSpeed{8.f};
constexpr f32 fastMoveScale{4.f};

void PKG::MovableCamera::connect(Window& win) noexcept{
    win.camera = this;
    this->win = &win;
    pitch = t.getEulerAngles().x;

    win.mouse.onPress.bind([window = &win](Mouse::Key key){
        if (key == Mouse::Key::right) window->mouse.lock();
    });


    win.mouse.onRelease.bind([window = &win](Mouse::Key key){
        if (key == Mouse::Key::right) window->mouse.unlock();
    }); 

    win.mouse.onScroll.bind([this](auto x){
        t += t.localvec({0, 0, -x});
    });

    win.mouse.onMove.bind([this, window = &win](vec2 delta){
        if (!window->mouse.held(Mouse::Key::right)) return;

        f32 nextPitch = clamp(pitch - delta.y * mouseSensitivity, -maxpitch, maxpitch);
        f32 pitchDelta = nextPitch - pitch;
        pitch = nextPitch;

        vec3 localUp = t.worldvec({0.f, 1.f, 0.f});
        t.rot = normalize(angleAxis(-delta.x * mouseSensitivity, localUp) * t.rot);

        vec3 localRight = t.worldvec({1.f, 0.f, 0.f});
        t.rot = normalize(angleAxis(pitchDelta, localRight) * t.rot);
    });
}

void PKG::MovableCamera::step(f32 dt) noexcept {
    if (!win) return;

    vec3 move{0.f};
    Input& input = win->input;
    if (input.held('S')) move.z += 1.f;
    if (input.held('W')) move.z -= 1.f;
    if (input.held('D')) move.x += 1.f;
    if (input.held('A')) move.x -= 1.f;
    if (input.held('E')) move.y += 1.f;
    if (input.held('Q')) move.y -= 1.f;

    f32 speed = moveSpeed * (input.held(340) || input.held(344) ? fastMoveScale : 1.f);
    vec3 planar{move.x, 0.f, move.z};
    if (dot(planar, planar) > 1.f) planar = normalize(planar);

    t.pos += t.worldvec(planar) * (speed * dt);
    t.pos.y += move.y * speed * dt;
};