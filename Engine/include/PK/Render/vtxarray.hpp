#pragma once
#include "./buffer.hpp"

#include <cstddef>

namespace pk {
    class VtxArray : public glResource<VtxArray> {
        friend Buffer;

        struct Builder {
            private:
                u32 index{0};
                u32 binding{0};
                size_t offset{0};

            public:
                Builder& setBD(u32 bind, u32 div) noexcept;

                Builder&  vec(i32 d=1) noexcept;
                Builder& ivec(i32 d=1) noexcept;
                Builder& uvec(i32 d=1) noexcept;
                Builder&  mat(i32 d)   noexcept;

                void operator()() noexcept { VtxArray().bind(); };
        };

        public:
            void bind() noexcept;
            Builder config() noexcept { bind(); return {}; }

            void bindBuffer(u32 bind, const Buffer&, BufferTar target, size_t stride) noexcept;
    };
}