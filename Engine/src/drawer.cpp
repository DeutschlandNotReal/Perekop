#define PK_INTERNAL
#include "./internal.hpp"
#include <PK/Render/scene.hpp>
#include <PK/Render/window.hpp>
#include <PK/Render/UI.hpp>

#include <PK/Physics/body.hpp>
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
        const MeshHandle* meshptr = model.mesh;

        if (!meshptr) {
            warn(std::format("Model {} missing mesh", (u32)model.id()));
            return;
        }

        const MeshHandle& mesh = *meshptr;

        if (!mesh.material) {
            warn(std::format("Mesh {} missing a material", (u32)mesh.id()));
            return;
        }

        if (!mesh.loaded()) {
            warn(std::format("Mesh {} isn't even loaded son", (u32)mesh.id()));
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

    void uirootrep(
        UIElementHandle& element, 
        vec2 size, vec2 pos,
        Shader::uniform Usize,
        Shader::uniform Upos,
        Shader::uniform UZ
    ) noexcept {
        pos  += element.pos * size;
        size *= element.size;

        Usize = size;
        Upos  = pos;
        UZ    = element.Z;
        if (element.type == UIElement::Type::image && element.image.getIndex()) 
            UIElement::shader.setTexture("T", 0, element.image);

        scene.draw(Scene::DrawType::array, 6);

        for (UIElementID id : element.children) 
            uirootrep(*id, size, pos, Usize, Upos, UZ);
    }

    void drawui() noexcept {
        UIElement::shader.use();
        UIElement::VAO.bind();

        auto Upos = UIElement::shader.getUniform("pos");
        auto Usize = UIElement::shader.getUniform("size");
        auto UZ = UIElement::shader.getUniform("Z");

        for (UIElementHandle& element : UIElementHandle::items) 
            if (element.parent == nullid) 
                uirootrep(element, {1.f, 1.f}, {0.f, 0.f}, Usize, Upos, UZ);
        
    }
}


void Perekop::initDrawer() {
    UIElement::VAO = VtxArray::create();
    UIElement::shader = {
        {ShaderType::vertex,   assets/"shaders/uivert.glsl"},
        {ShaderType::fragment, assets/"shaders/uifrag.glsl"}
    };
}

void Perekop::stepDrawer() {
    if (!Perekop::window.camera) {
        warn("Camera missing");
        return;
    };
    
    const mat4 VP = window.camera->VP();

    Mesh::VAO.bind();
    for (const ModelHandle& model : ModelHandle::items)
        draw(model, VP);

    drawui();

    Perekop::onRender();

    scene.swap();
    window.makeFocus();
    scene.setMode(Scene::Raster::fill);

    scene.viewport(window.getSize());
    scene.fill({.15f, .15f, .15f, 1.f});
    scene.clear((i32)Scene::Field::depth | (i32)Scene::Field::colour);
}