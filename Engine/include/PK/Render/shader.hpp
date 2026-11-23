#pragma once
#include "./texture.hpp"
#include <PK/Math/transform.hpp>

#include <filesystem>
#include <initializer_list>
#include <source_location>

namespace pk {
    enum class ShaderType {
        vertex   = 0x8B31,
        fragment = 0x8B30
    };

    class ShaderStage {
        friend class Scene;
        friend class shader;

        u32 index{0};

        public:
            ShaderStage(ShaderType type, const std::filesystem::path&) noexcept;
            ShaderStage(ShaderType type, std::string_view) noexcept;

            unsigned getIndex() const noexcept {
                return index;
            }
    };

    class Shader {
        friend struct Scene;
        u32 index{0};
        
        public:
            class uniform {
                friend class Scene;
                friend Shader;

                u32 program{0}, index{0};

                uniform(u32 program, std::string_view name, std::source_location loc = std::source_location::current()) noexcept;
            
                public:
                    i32   operator=(i32)   noexcept;
                    f32 operator=(f32) noexcept;
                    vec2  operator=(vec2)  noexcept;
                    vec3  operator=(vec3)  noexcept;
                    vec4  operator=(vec4)  noexcept;
                    mat3  operator=(mat3)  noexcept;
                    mat4  operator=(mat4)  noexcept;

                    u32 getIndex() const noexcept {
                        return index;
                    }
            };

            Shader() = default;
            Shader(std::initializer_list<ShaderStage> stages) noexcept;

            void use() const noexcept;
            uniform getUniform(std::string_view name, std::source_location loc = std::source_location::current()) const noexcept;
            void setTexture(std::string_view name, u32 slot, glRefference<Texture>) noexcept;
    };
}