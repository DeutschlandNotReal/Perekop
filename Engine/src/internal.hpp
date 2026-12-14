#pragma once
#include <PK/Physics/BVH.hpp>
#include <PK/Physics/model.hpp>
#include <PK/Render/shader.hpp>

namespace Perekop {
    inline pk::BVH<pk::ModelID> modelBVH;

    void initDrawer();
    void initRender();

    void stepDrawer();
    void stepPhysics(f32);
}

void solveJoints(f32) noexcept;