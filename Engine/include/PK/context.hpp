#pragma once
#include <PK/Render/mesh.hpp>
#include <PK/Physics/model.hpp>
#include <PK/Physics/body.hpp>
#include <PK/Physics/joint.hpp>
#include <PK/Physics/BVH.hpp>
#include <PK/Render/window.hpp>
#include <PK/Render/scene.hpp>

#include <filesystem>

namespace pk {
    using rayresult = pk::BVH<ModelID>::rayresult;
}

namespace Perekop {
    inline std::filesystem::path assets{"assets"};

    const pk::BVH<pk::ModelID>& getModelBVH() noexcept;

    pk::rayresult raycast(pk::ray, pk::vector<u32>* trace) noexcept;
    inline pk::Window window;
    inline pk::Scene  scene;
}