#pragma once
#include "./memory.hpp"

namespace pk {
    template <typename T = void> class span {
        T* data{nullptr}, *cap{nullptr};

        public:
            constexpr auto* begin(this auto&& s) noexcept { return s.data; }
            constexpr auto* end(this auto&& s) noexcept { return s.cap; }
            constexpr auto& operator[](this auto&& s, u32 i) noexcept { return s.data[i]; }

            constexpr u32 size() const noexcept { return cap - data; }

            constexpr span() = default;
            constexpr span(T* single) noexcept: data(single), cap(single+1) {}
            constexpr span(T* first, T* end) noexcept: data(first), cap(end) {}
            constexpr span(T* first, u32 n) noexcept: data(first), cap(first + n) {}
            
            template <u32 L> constexpr span(T (&items)[L]): data(items), cap(items+L) {}

            constexpr explicit operator bool() const noexcept { return data != nullptr; }
            constexpr bool operator!()         const noexcept { return data == nullptr; }

            template <typename C>
            constexpr span(C& container) noexcept requires(
                std::is_convertible_v<decltype(container.begin()), T*> &&
                std::is_convertible_v<decltype(container.end()), T*>
            ):
                data((T*)container.begin()),
                cap((T*)container.end())
            {}

            auto select(this auto&& self, u32 i, u32 j) noexcept {
                return decltype(*self) {self.data+i, j-i};
            }
    };

    template <> class span<void> {
        char* data{nullptr}, *cap{nullptr};

        public:
            constexpr const void* begin() const noexcept { return data; }
            constexpr const void* end()   const noexcept { return cap; }
            constexpr u32 size() const noexcept { return cap - data; }

            constexpr explicit operator bool() const noexcept { return data != nullptr; }
            constexpr bool operator!()         const noexcept { return data == nullptr; }
    
            template <typename T> T& operator[](u32 i) noexcept {
                return *((T*)data + i);
            }

            template <typename T> const T& operator[](u32 i) const noexcept {
                return *((const T*)data + i);
            }

            template <typename C>
            constexpr span(C& container) noexcept requires(
                std::is_convertible_v<decltype(container.begin()), void*> &&
                std::is_convertible_v<decltype(container.end()), void*>
            ):
                data((char*)container.begin()),
                cap((char*)container.end())
            {}
    };
}