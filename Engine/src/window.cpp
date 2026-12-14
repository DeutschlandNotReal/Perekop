#define PK_INTERNAL

#include <PK/Render/camera.hpp>
#include <PK/Render/window.hpp>

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stb_image.h>
#include <string>
using namespace pk;

Window Window::create(i32 width, i32 height, const char* title) noexcept {
    Window win;
    win.handle = glfwCreateWindow(width, height, title, nullptr, nullptr);
    if (!win.handle) return win;

    glfwSetWindowUserPointer(win.handle, &win);
    
    glfwSetWindowSizeCallback(win.handle, [](GLFWwindow* native, i32 width, i32 height) {
        Window* self = (Window*) glfwGetWindowUserPointer(native);
        if (!self) return;

        self->onResize.invoke({width, height});
    });

    glfwSetWindowRefreshCallback(win.handle, [](GLFWwindow* native) {
        Window* self = (Window*)glfwGetWindowUserPointer(native);
        if (!self) return;

        int w, h;
        glfwGetWindowSize(native, &w, &h);
        glViewport(0, 0, w, h);
        self->onRefresh.invoke();
    });

    glfwSetKeyCallback(win.handle, [](GLFWwindow* native, i32 key, i32, i32 action, i32) {
        Window* self = (Window*)glfwGetWindowUserPointer(native);
        if (!self) return;
        
        if (action == GLFW_PRESS)
            self->input.onPress.invoke(key);
        else if (action == GLFW_RELEASE)
            self->input.onRelease.invoke(key);
    });

    glfwSetMouseButtonCallback(win.handle, [](GLFWwindow* native, i32 button, i32 action, i32) {
        Window* self = (Window*)glfwGetWindowUserPointer(native);
        if (!self) return;
     
        if (action == GLFW_PRESS)
            self->mouse.onPress.invoke((Mouse::Key) button);
        else if (action == GLFW_RELEASE)
            self->mouse.onRelease.invoke((Mouse::Key) button);
    });

    glfwSetScrollCallback(win.handle, [](GLFWwindow* native, f64, f64 y) {
        auto* self = (Window*)glfwGetWindowUserPointer(native);

        if (!self) return;
        self->mouse.onScroll.invoke(y);
    });

    glfwSetCursorPosCallback(win.handle, [](GLFWwindow* native, f64 x, f64 y) {
        auto* self = (Window*)glfwGetWindowUserPointer(native);
        if (!self) return;
        vec2 position{x, y};

        vec2 delta = position - exchange(self->mouse.mousepos, position);

        if (dot(delta, delta) == 0.f) return;

        if (exchange(self->mouse.skipmove, false)) return;

        self->mouse.onMove.invoke(delta);
    });

    return win;
}

void Window::setTitle(std::string_view title) noexcept {
    std::string owned{title};
    glfwSetWindowTitle(handle, owned.c_str());
}

bool Window::setIcon(const std::filesystem::path& path) noexcept {
    if (!handle) return false;

    i32 width, height;
    std::string filename = path.string();
    unsigned char* pixels = stbi_load(filename.c_str(), &width, &height, nullptr, 4);
    if (!pixels) return false;

    GLFWimage image{width, height, pixels};
    glfwSetWindowIcon(handle, 1, &image);
    stbi_image_free(pixels);
    return true;
}

void Window::setSize(ivec2 size) noexcept {
    glfwSetWindowSize(handle, size.x, size.y);
}

ivec2 Window::getSize() const noexcept {
    i32 width, height;
    glfwGetWindowSize(handle, &width, &height);
    return {width, height};
}

void Window::maximize() noexcept {
    glfwMaximizeWindow(handle);
}

void Window::minimize() noexcept {
    glfwIconifyWindow(handle);
}

void Window::exit() noexcept {
    if (!handle) return;
    glfwDestroyWindow(handle);
    handle = nullptr;
}

void Window::show() noexcept {
    glfwShowWindow(handle);
}

bool Window::closing() const noexcept {
    return !handle || glfwWindowShouldClose(handle);
}

void Window::makeFocus() noexcept {
    glfwMakeContextCurrent(handle);
}

void Mouse::setPos(vec2 pos) noexcept {
    mousepos = pos;
    glfwSetCursorPos(*win, pos.x, pos.y);
}

void Mouse::lock() noexcept {
    skipmove = true;
    glfwSetInputMode(*win, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void Mouse::unlock() noexcept {
    skipmove = false;
    glfwSetInputMode(*win, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
}

bool Mouse::isLocked() const noexcept {
    return glfwGetInputMode(*win, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;
}

vec2 Mouse::getPos() const noexcept {
    f64 x, y;
    glfwGetCursorPos(*win, &x, &y);
    return {x, y};
}

ray Mouse::getRay() const noexcept {
    Camera* cam = win->camera;
    if (!cam) return {};
    vec2 size = win->getSize();
    if (size.x <= 0.f || size.y <= 0.f) return {};

    vec2 pos = isLocked() ? size * .5f : getPos();

    vec2 ndc = vec2{
        2.f * pos.x / size.x - 1.f,
        1.f - (2.f * pos.y) / size.y
    } * cam->tanFov();

    float aspect = size.x / size.y;

    vec3 ldir(ndc.x * aspect, ndc.y, -1.f);
    
    return {
        cam->t.pos,
        cam->t.worldvec(ldir)
    };
}

bool Mouse::held(Mouse::Key key) const noexcept {
    return glfwGetMouseButton(*win, (i32) key) == GLFW_PRESS;
}

bool Input::held(i32 key) const noexcept {
    return glfwGetKey(*win, key) == GLFW_PRESS;
}

Window::Window(Window&& other) noexcept:
    input(this),
    mouse(this),
    handle(exchange(other.handle, nullptr))
{
    if (handle) glfwSetWindowUserPointer(handle, this);
}

Window& Window::operator=(Window&& other) noexcept {
    if (&other == this) return *this;

    exit();
    exchange(handle, other.handle, nullptr);
    if (handle) glfwSetWindowUserPointer(handle, this);
    return *this;
}