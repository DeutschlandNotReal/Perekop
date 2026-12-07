#include <PK/tick.hpp>
#include <PK/context.hpp>
#include <PK/Render/material.hpp>
#include <PK/Render/window.hpp>
#include <PK/Math/random.hpp>
#include <PK/Render/scene.hpp>
#include <PK/Math/format.hpp>
  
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

    struct WireboxRender {
        vec3 pos;
        mat3 rot;
        vec3 ext;
        vec4 col;
    };

    static vector<WireboxRender> wireboxes;
    static consumer<> wireboxdraw;
    void loadWirebox() noexcept {
        static VtxArray VAO; static Buffer IBO;
        VAO = VtxArray::create();
        IBO = Buffer::create();

        VAO.config()
            .setBD(1, 1)
            .vec(3) // pos
            .mat(3) // rot
            .vec(3) // ext
            .vec(4) // col
        ();

        static Shader shader;
        shader = {
        {ShaderType::vertex,   assets/"shaders/cubevert.glsl"},
        {ShaderType::fragment, assets/"shaders/cubefrag.glsl"}
        };

        shader.use();
        static auto uCAM = shader.getUniform("VP");
        
        wireboxdraw = [&]{
            VAO.bind();

            IBO.upload(
                BufferTar::array,
                BufferUse::dynamic,
                wireboxes
            );

            VAO.bindBuffer(
                1,
                IBO,
                BufferTar::array,
                sizeof(WireboxRender)
            );

            shader.use();
            uCAM = window.camera->VP();
            scene.drawInstanced(
                Scene::DrawType::array,
                24,
                wireboxes.size(),
                Scene::Primitive::lines
            );
        };
    }

    void loadBVHView() {
        postrender.bind([&]{
            const span<ModelBVH::node> nodes = Perekop::getModelBVH().getNodes();
            auto VP = window.camera->VP();

            if (true) return;
            
            for (const ModelHandle& model : ModelHandle::items) {
                AABB bounds = model.bounds.transform(model.t, model.scale);
                wireboxes.emplace(
                    model.bounds.getCentre(),
                    mat3{1.f},
                    model.bounds.getExtent(),
                    vec4{0.f, 1.f, 0.f, .3f}
                );
            }

            for (const ModelHandle& model : ModelHandle::items) {
                wireboxes.emplace(
                    model.bounds.getCentre() + model.t.pos,
                    (mat3) model.t,
                    model.bounds.getExtent(),
                    vec4{0.f, 0.f, 1.f, .3f}
                );
            }

            for (const auto& node : nodes) {
                if (window.input.held('L') && !node.leaf) continue;

                wireboxes.emplace(
                    node.bounds.getCentre(),
                    mat3{1.f},
                    node.bounds.getExtent(),
                    vec4{.3f, .3f, .3f, .05f}
                );
            }
        });
    }
}

void Perekop::onInit() {
    loadShaders();
    loadIcon();
    loadWirebox();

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


static ModelID lasthit;
static vector<u32> raytrace;
void Perekop::onStep(f32 dt) {
    camera.step(dt);


    raytrace.clear();
    rayresult hit = Perekop::raycast(mouse.getRay(), &raytrace);

    if (hit.hit) {
        lasthit = hit.hit;
        const auto& nodes = Perekop::getModelBVH().getNodes();
        Model& model = *hit.hit.get();

        AABB bounds = model.bounds.transform(model.t);
        wireboxes.emplace(
            bounds.getCentre(),
            mat3{1.f},
            bounds.getExtent(),
            vec4{1.f, 1.f, 0.f, .3f}
        );

        if (false) for (u32 id : raytrace) {
            AABB box = nodes[id].bounds;

            static constexpr vec4 colA = {1.f, .0f, .0f, .3f};
            static constexpr vec4 colB = {.0f, 1.f, .0f, .3f};
            wireboxes.emplace(
                box.getCentre(),
                mat3{1.f},
                box.getExtent(),
                mix(colA, colB, id / (float) raytrace.size())
            );
        }
    }

    if (lasthit) {
        if (mouse.held(Mouse::Key::left)) {
            if (lasthit.get()) lasthit.get()->destroy();
        }
    }
}

void Perekop::onRender() {
    if (input.held('R')) return;
    postrender.invoke();
    wireboxdraw();
    wireboxes.clear();
}

void Perekop::onExit() {}
