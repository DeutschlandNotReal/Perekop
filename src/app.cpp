#include <PK/tick.hpp>
#include <PK/context.hpp>
#include <PK/Render/material.hpp>
#include <PK/Render/window.hpp>
#include <PK/Math/random.hpp>
#include <PK/Render/scene.hpp>
  
#include "./loader.hpp"
#include "./movecam.hpp"
using namespace pk;

PKG::MovableCamera camera;
using Perekop::assets;
using Perekop::window;
using Perekop::scene;

static auto& mouse = window.mouse;
static auto& input = window.input;

static Event<> postrender;

namespace {
    Material mainMaterial;

    void loadShaders() {
        mainMaterial.shader = {
            {ShaderType::vertex,   assets/"shaders/vert.glsl"},
            {ShaderType::fragment, assets/"shaders/frag.glsl"}
        };

        const Texture& T = handle<Texture>::create(assets/"images/test.jpg");

        mainMaterial.textures[0] = T;
    }

    void loadIcon() {
        window.setIcon(assets/"images/icon.png");
    }

    void loadBVHView() {
        static VtxArray VAO_BVH = VtxArray::create();

        static Shader Shader_BVH;
        Shader_BVH = Shader{
            {ShaderType::vertex,   assets/"shaders/cubevert.glsl"},
            {ShaderType::fragment, assets/"shaders/cubefrag.glsl"}
        };

        Shader_BVH.use();
        static auto uROT = Shader_BVH.getUniform("rot");
        static auto uPOS = Shader_BVH.getUniform("pos");
        static auto uEXT = Shader_BVH.getUniform("ext");
        static auto uCOL = Shader_BVH.getUniform("col");
        static auto uCAM = Shader_BVH.getUniform("VP");

        postrender.bind([&]{
            VAO_BVH.bind();
            Shader_BVH.use();

            const span<ModelBVH::node> nodes = Perekop::getModelBVH().getNodes();

            uCAM = window.camera->VP();
            auto getColour = [](i32 n)->vec4{
                static constexpr vec4 COL_A{.4f, .4f, .4f, .05f};
                static constexpr vec4 COL_B{.9f, .2f, .2f, .2f};

                return COL_A + (COL_B - COL_A) * glm::min(n * rcp(5.f), 1.f);
            };
            
            uROT = mat3{1.f};
            for (const ModelHandle& model : ModelHandle::items) {
                AABB bounds = model.bounds.transform(model.t, model.scale);
                uPOS = bounds.getCentre();
                uEXT = bounds.getExtent();
                uCOL = vec4{0.f, 1.f, 0.f, 0.3f};

                scene.draw(Scene::DrawType::array, 36);
            }

            for (const ModelHandle& model : ModelHandle::items) {
                uROT = (mat3) model.t;
                uPOS = model.bounds.getCentre() + model.t.pos;
                uEXT = model.bounds.getExtent();
                uCOL = vec4{0.f, 0.f, 1.f, 0.3f};

                scene.draw(Scene::DrawType::array, 36);
            }

            uROT = mat3{1.f};
            for (const auto& node : nodes) {
                if (window.input.held('L') && !node.leaf) continue; 
                uPOS = node.bounds.getCentre();
                uEXT = node.bounds.getExtent();
                uCOL = node.leaf ? getColour(abs(node.lhs - node.rhs)) : vec4{.4f, .4f, .4f, .05f};
   
                scene.draw(Scene::DrawType::array, 36);
            }
        });
    }
}

void Perekop::onInit() {
    loadShaders();
    loadIcon();

    camera.connect(window);

    vector<Model> placements;
    PKG::ImportPlacement(
        assets/"models/zelensky.glb",
        placements,
        [](MeshHandle& mesh, auto name){
            pk::success(std::format("Loading mesh {}, ID {}", name, (u32)mesh.getID()));
            mesh.tag = name[0];
            mesh.material = &mainMaterial;
            mesh.load();
            mesh.synctraits();
        }
    );

    auto rd = std::random_device();
    RNG rng(rd());

    i32 k = 200;
    while (--k > 0) {
        vec3 at = randomvec(rng, vec3{-50}, vec3{50});
        vec3 to = randomvec(rng, vec3{-50}, vec3{50});

        Transform T = Transform(at).lookAlong(normalize(to));


        for (const Model& place : placements) {
            ModelHandle& model = ModelHandle::create(place);
            model.t *= T;

            BodyHandle& body = BodyHandle::create(model);
            body.iMass = pk::rcp(1);
            body.vel = cross(
                getWeight(body.t), 
                vec3{0, 1, 0}
            ) * 5.f;
        }
    }
    
    loadBVHView();
}

static vector<u32> raytrace;
void Perekop::onStep(f32 dt) {
    camera.step(dt);


    raytrace.clear();
    rayresult hit = Perekop::raycast(mouse.getRay(), &raytrace);

    if (hit.dst >= 0.f) {
        pk::success(std::format("things ARE being hit: {}, {:.2f} dst", (u32) hit.hit, hit.dst));
    }
}

void Perekop::onRender() {
    if (input.held('R')) return;
   postrender.invoke();
}

void Perekop::onExit() {}
