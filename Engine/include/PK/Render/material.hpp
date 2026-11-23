#pragma once
#include "./texture.hpp"
#include "./shader.hpp"
#include <PK/Core/array.hpp>

namespace pk {
    class Material {
        friend class Scene;
        
        public:
            array<glRefference<Texture>, 1> textures;
            Shader shader;    
    };
}