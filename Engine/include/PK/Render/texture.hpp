#pragma once
#include "./glresource.hpp"
#include <PK/Math/transform.hpp>

#include <filesystem>

namespace pk{
    class Texture : public glResource<Texture> {
        ivec2 size{0};
    
        public:
            Texture() = default;
            Texture(const std::filesystem::path&) noexcept;

            ivec2 getSize() const noexcept { return size; }
            
            void allocate(
                ivec2 dimension,
                u32  format
            );
    };
}