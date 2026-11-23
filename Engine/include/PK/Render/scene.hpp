#pragma once
#include "./framebuffer.hpp"
#include "./material.hpp"
#include "./window.hpp"

namespace pk {
    class Scene {
        Texture colour;
        Renderbuffer depth;
        Framebuffer FBO;

        public:
            Window* window{nullptr};
            Scene() noexcept = default;

            enum class Raster {
                fill  = 0x1B02,
                line  = 0x1B01,
                point = 0x1B00
            };

            enum class Primitive {
                points = 0x0000,
                lines  = 0x0001,
                trigs  = 0x0004
            };

            enum class Field {
                depth  = 0x0100,
                colour = 0x4000
            };

            enum class DrawType {
                elem   = 0,
                array  = 1
            };

            void draw(DrawType, i32, Primitive mode = Primitive::trigs) noexcept;
            void drawInstanced(DrawType, i32, i32 entities, Primitive mode = Primitive::trigs) noexcept;

            void bind() noexcept;
            void setMode(Raster mode);

            void fill(vec4) noexcept;
            void clear(i32 flags) noexcept;

            void viewport(ivec2 size) noexcept;
            void viewport(ivec2 origin, ivec2 size) noexcept;

            void swap() noexcept;

            static Scene create() {
                Scene scene;
                scene.colour = Texture::create();
                scene.depth  = Renderbuffer::create();
                scene.FBO    = Framebuffer::create();

                return scene;
            }

            Scene(Scene&& other) noexcept = default;
            Scene& operator=(Scene&& other) noexcept = default;
    };
}