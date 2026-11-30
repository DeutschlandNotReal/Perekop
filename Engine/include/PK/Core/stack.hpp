#pragma once
#include <PK/Math/number.hpp>
#include "./array.hpp"
#include <utility>

namespace pk {
    template <typename T, u32 n = 0>
    class stack {
        array<T, n> data;
        u32 ptr{0};

        public:
            auto& operator[](this auto&& self, u32 i) noexcept { return self.data[i]; }
            auto& peek(this auto&& self, u32 i) noexcept { return self.data[self.ptr]; }

            template <typename... args>
            T& push(args... arg) noexcept { return data[ptr++] = T(std::forward<args>(arg)...); }
            T  pop() noexcept { return data[--ptr]; }

            u32 size() const noexcept { return ptr; }
    };
}