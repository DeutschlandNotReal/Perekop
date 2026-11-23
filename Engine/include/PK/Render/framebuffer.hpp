#pragma once
#include "./texture.hpp"

namespace pk {
    class Renderbuffer : public glResource<Renderbuffer> {
        public:
            void bind() const noexcept;
 
            void allocate(u32 width, u32 height, u32 format);
    };

     class Framebuffer : public glResource<Framebuffer> {
        public:
            void bind() const noexcept;
   
            void attach(Texture& texture, u32 slot = 0);
            void attach(Renderbuffer& renderbuffer);

            bool complete() const noexcept;
    };
}
