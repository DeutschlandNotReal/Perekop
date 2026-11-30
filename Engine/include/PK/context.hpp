#pragma once
#include <PK/Render/Mesh.hpp>
#include <PK/Physics/Model.hpp>
#include <PK/Physics/Body.hpp>
#include <PK/Physics/Joint.hpp>
#include <PK/Physics/ModelBVH.hpp>
#include <PK/Render/window.hpp>
#include <PK/Render/scene.hpp>

#include <filesystem>

namespace pk {
    using rayresult = pk::ModelBVH::rayresult;
}

namespace Perekop {
    inline std::filesystem::path assets{"assets"};

    const pk::ModelBVH& getModelBVH() noexcept;

    pk::rayresult raycast(pk::ray, pk::vector<u32>* trace) noexcept;
    inline pk::Window window;
    inline pk::Scene  scene;
}