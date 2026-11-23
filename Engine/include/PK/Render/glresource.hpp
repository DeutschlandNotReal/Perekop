#pragma once
#include <PK/Math/number.hpp>

namespace pk {
    template <typename T> class glRefference {
        protected:
            u32 index{0};
        
        public:
            u32 getIndex() const noexcept { return index; }
    };

    template <typename T> class glResource : public glRefference<T>{
        friend class Scene;
        protected:
            using glRefference<T>::index;
            
        public:
            static T create();
            glResource() = default;

            glResource(const glResource&) = delete;
            glResource& operator=(const glResource&) = delete;
            
            glResource(glResource&& from) noexcept;
            glResource& operator=(glResource&& from) noexcept;
            ~glResource();
    };
}