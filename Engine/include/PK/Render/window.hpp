#pragma once
#include "./camera.hpp"
#include <PK/Util/events.hpp>

#include <filesystem>

struct GLFWwindow;

namespace pk {
    class Window;

    class Mouse {
        friend Window;
        Window* win;
        Mouse(Window* win) noexcept: win(win) {}

        vec2 mousepos{0.f};
        bool skipmove{false};
        public:
            enum class Key { left = 0, right, middle };
            Event<vec2>  onMove;
            Event<Key>   onPress;
            Event<Key>   onRelease;
            Event<f32>   onScroll;
            bool held(Key key) const noexcept;

            vec2 getPos() const noexcept;
            void setPos(vec2) noexcept;
            ray  getRay() const noexcept;

            void lock() noexcept;
            void unlock() noexcept;
            bool isLocked() const noexcept;
            Mouse(Mouse&&) noexcept = default;
            Mouse& operator=(Mouse&&) noexcept = default;
    };

    class Input {
        friend Window;
        Window* win;
        Input(Window* win) noexcept: win(win) {}

        public:
            Event<i32> onPress;
            Event<i32> onRelease;
            bool held(i32 key) const noexcept;
            Input(Input&&) noexcept = default;
            Input& operator=(Input&&) noexcept = default;
    };

    class Window {
        GLFWwindow* handle;

        public:
            Input input = this;
            Mouse mouse = this;

            Event<>      onRefresh;
            Event<vec2>  onResize;

            Window() = default;
            Window(const Window&) = delete;
            Window& operator=(const Window&) = delete;
            Window(Window&&) noexcept;
            Window& operator=(Window&&) noexcept; 

            operator GLFWwindow*() const noexcept { return handle; }
            Camera* camera{nullptr};
            static Window create(i32 width, i32 height, const char* title) noexcept;

            void setTitle(std::string_view) noexcept;
            bool setIcon(const std::filesystem::path&) noexcept;
            void maximize() noexcept;
            void minimize() noexcept;
            
            void setSize(ivec2) noexcept;
            ivec2 getSize() const noexcept;

            void exit() noexcept;
            void show() noexcept;
            bool closing() const noexcept;
            void makeFocus() noexcept;
    };
}