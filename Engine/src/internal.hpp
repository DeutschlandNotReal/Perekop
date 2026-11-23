#pragma once
#include <PK/Physics/ModelBVH.hpp>
#include <PK/Render/shader.hpp>

namespace Perekop {
    inline pk::ModelBVH ModelBVH;

    void initDrawer();
    void initRender();

    void stepDrawer();
    void stepPhysics(f32);
}