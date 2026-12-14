#pragma once

#include "./texture.hpp"
#include "./vtxarray.hpp"
#include "./shader.hpp"
#include <PK/Core/set.hpp>
#include <PK/Math/transform.hpp>

#include <string>

namespace pk {
    class UIElement;

    using UIElementID     = SID<UIElement>;
    using UIElementHandle = handle<UIElement>;
    // bloat implement?
    class UIElement {
        public:
            enum class Type {
                frame,
                label,
                image
            };

        private:
            UIElement(Type type) noexcept: type(type) {}
        public:
            static inline VtxArray VAO;
            static inline Shader shader;
            Type type;

            union {
                struct {
                    // for frame
                };

                struct {
                    std::string* text = nullptr;
                };

                struct {
                    glRefference<Texture> image;
                };
            };

            SID<UIElementID> parent;
            vector<UIElementID> children;
            float Z{0.f};

            vec2 size{0}, pos{0}; // [0-1] range for both axes

            UIElement() = delete;
            UIElement(UIElement&&) = default;
            UIElement& operator=(UIElement&&) = default;
            
            static UIElement frameElement() noexcept {
                return {Type::frame};
            }

            static UIElement labelElement(std::string* text) noexcept {
                UIElement label{Type::label};
                label.text = text;
                
                return label;
            }

            static UIElement imageElement(glRefference<Texture> texture) noexcept {
                UIElement image{Type::image};
                image.image = texture;

                return image;
            }
    };
}