#define PK_INTERNAL
#include "./internal.hpp"
#include <PK/Render/scene.hpp>
#include <PK/Render/window.hpp>

#include <PK/Physics/Body.hpp>
#include <PK/context.hpp>
#include <PK/Math/format.hpp>
#include <PK/tick.hpp>
#include <PK/Util/time.hpp>

#include <glad/glad.h>
#include <glfw/glfw3.h>

using namespace pk;
using Perekop::window;
using Perekop::scene;

namespace {
    void draw(const ModelHandle& model, const mat4& VP) noexcept {
        const MeshHandle* meshptr = model.meshID.get();

        if (!meshptr) {
            warn(std::format("Model {} missing mesh", (u32)model.getID()));
            return;
        }

        const MeshHandle& mesh = *meshptr;

        if (!mesh.material) {
            warn(std::format("Mesh {} missing a material", (u32)mesh.getID()));
            return;
        }

        if (!mesh.loaded()) {
            warn(std::format("Mesh {} isn't even loaded son", (u32)mesh.getID()));
            return;
        }

        Shader& shader = mesh.material->shader;
        shader.use();
        shader.getUniform("MVP") = VP * (mat4) model.t;
        shader.getUniform("scale")  = model.scale;

        shader.setTexture("T", 0, mesh.material->textures[0]);

        Mesh::VAO.bindBuffer(0, mesh.VBO, BufferTar::array,   sizeof(Mesh::Vertex));
        Mesh::VAO.bindBuffer(0, mesh.EBO, BufferTar::element, 0);

        scene.draw(Scene::DrawType::elem, mesh.ind.size());
    }
}


void Perekop::initDrawer() {

}

void Perekop::stepDrawer() {
    if (!Perekop::window.camera) {
        warn("Camera missing");
        return;
    };

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    Perekop::scene.setMode(Scene::Raster::fill);

    const mat4 VP = Perekop::window.camera->VP();

    scene.viewport(window.getSize());
    scene.fill({.15f, .15f, .15f, 1.f});
    scene.clear((i32)Scene::Field::depth | (i32)Scene::Field::colour);

    Mesh::VAO.bind();
    for (const ModelHandle& model : ModelHandle::items)
        draw(model, VP);

    glDisable(GL_DEPTH_TEST);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glBlendEquation(GL_FUNC_ADD);

    Perekop::onRender();
    glEnable(GL_DEPTH_TEST);
    scene.swap();
}