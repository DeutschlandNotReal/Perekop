#include <PK/tick.hpp>
#include <PK/context.hpp>
#include <PK/Render/material.hpp>
#include <PK/Render/window.hpp>
#include <PK/Render/scene.hpp>
#include <PK/Math/format.hpp>
#include <PK/Render/UI.hpp>
  
#include "./loader.hpp"
#include "./movecam.hpp"
using namespace pk;

PKG::MovableCamera camera;
using Perekop::assets;
using Perekop::window;
using Perekop::scene;

static auto& mouse = window.mouse;
static auto& input = window.input;
static bool rightDragged{false};
static bool cloneRequested{false};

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

    void destroyPlacement(ModelHandle& model) {
        const BodyID bodyID = model.body;
        BodyHandle* body = bodyID;
        if (bodyID && (!body || body->model == model.id())) {
            for (u32 i{0}; i < JointHandle::items.size();) {
                JointHandle& joint = JointHandle::items.begin()[i];
                if (joint.A.body == bodyID || joint.B.body == bodyID)
                    joint.destroy();
                else
                    ++i;
            }

            if (body)
                body->destroy();
        }

        model.destroy();
    }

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

}

void Perekop::onInit() {
    loadShaders();
    loadIcon();
    loadWirebox();

    camera.connect(window);

    mouse.onPress.bind([](Mouse::Key key) {
        if (key == Mouse::Key::right)
            rightDragged = false;
    });

    mouse.onMove.bind([](vec2) {
        if (mouse.held(Mouse::Key::right))
            rightDragged = true;
    });

    mouse.onRelease.bind([](Mouse::Key key) {
        if (key == Mouse::Key::right)
            cloneRequested = !rightDragged;
    });

    vector<Model> placements;
    PKG::ImportPlacement(
        assets/"models/zelensky.glb",
        placements,
        [](MeshHandle& mesh, auto name){
            pk::success(std::format("Loading mesh {}, ID {}", name, (u32)mesh.id()));
            mesh.tag = name[0];
            mesh.material = &mainMaterial;
            mesh.load();
            mesh.synctraits();
        }
    );

    // Fixed offsets make ray and collision tests repeatable.
    const vec3 offsets[] = {
        {-1.5f, 0.f, -8.f},
        { 1.5f, 0.f, -8.f}
    };

    for (u32 k{0}; k < 2; ++k) {
        Transform T{offsets[k]};
        BodyID rootID;

        for (const Model& place : placements) {
            ModelHandle& model = ModelHandle::create(place);
            model.t = T * model.t;

            BodyHandle& body = BodyHandle::create(model);
            body.iMass = pk::rcp(1);
            body.tag = k + 1;
            body.shapeType = physics::shapeType::precise;

            if (!rootID) {
                rootID = body.id();
                body.vel = k == 0 ? vec3{1.f, 0.f, 0.f} : vec3{-1.f, 0.f, 0.f};
            } else {
                BodyHandle* root = rootID;
                body.vel = root->vel;
                vec3 anchor = root->t.pos;
                JointHandle::create(Joint::makeWeld())
                    .attach0(*root, root->t.localpnt(anchor))
                    .attach1(body, body.t.localpnt(anchor));
            }
        }
    }

    UIElement& yo = UIElementHandle::create(UIElement::imageElement(
        mainMaterial.textures[0]
    ));

    yo.size = vec2{.5f, .5f};

    UIElement& yo2 = UIElementHandle::create(UIElement::imageElement(
        mainMaterial.textures[0]
    ));
    yo.Z = .91f;

    yo2.size = vec2{.56, .9f};
    yo2.Z = .9f;
    
}

static vector<u32> meshRaytrace;
static float cooldown = 0.f;
void Perekop::onStep(f32 dt) {
    cooldown = max(0.f, cooldown - dt);
    camera.step(dt);

    meshRaytrace.clear();
    ray currentRay = mouse.getRay();
    rayresult hit = Perekop::raycast(currentRay, nullptr);

    if (hit.hit) {
        ModelHandle* mptr = hit.hit;
        if (!mptr) return;

        Model& model = *mptr;

        if (input.held('F')) {
            if (BodyHandle* body = model.body; body && body->model == hit.hit->id())
                body->applyImpulse(normalize(currentRay.dir) * (.5f * dt), hit.pos);
        }

        AABB bounds = model.bounds.transform(model.t, model.scale);
        wireboxes.emplace(
            bounds.getCentre(),
            mat3{1.f},
            bounds.getExtent(),
            vec4{1.f, 1.f, 0.f, .3f}
        );

        MeshHandle* mesh = model.mesh;
        if (mesh) {
            ray local = currentRay.localray(model.t);
            local.pos /= model.scale;
            local.dir /= model.scale;
            mesh->raycast(local, &meshRaytrace);

            const auto nodes = mesh->bvh.getNodes();
            auto drawNode = [&](const BVH<Mesh::Triangle>::node& node) {
                if (input.held('L') && !node.leaf) return;

                wireboxes.emplace(
                    model.t.worldpnt(node.bounds.getCentre() * model.scale),
                    (mat3) model.t,
                    node.bounds.getExtent() * glm::abs(model.scale),
                    node.leaf ? vec4{1.f, .2f, .8f, .45f} : vec4{.1f, .8f, 1.f, .3f}
                );
            };

            if (input.held('B')) {
                for (const auto& node : nodes)
                    drawNode(node);
            } else {
                for (u32 id : meshRaytrace)
                    drawNode(nodes[id]);
            }
        }

        if (cooldown != 0.f) {
            cloneRequested = false;
            return;
        }

        if (mouse.held(Mouse::Key::left)) {
            cloneRequested = false;
            destroyPlacement(*hit.hit);
            cooldown += .5f;
        } else if (cloneRequested) {
            cloneRequested = false;
            const ModelID sourceModelID = hit.hit->id();
            const BodyID sourceBodyID = hit.hit->body;
            ModelHandle& newmodel = hit.hit->clone();
            newmodel.body = nullid;

            if (BodyHandle* sourceBody = sourceBodyID;
                sourceBody && sourceBody->model == sourceModelID) {
                BodyHandle& newbody = sourceBody->clone();
                newbody.model = newmodel.id();
                newbody.tag = 0;
                newmodel.body = newbody.id();
                newbody.vel *= -1.f;
            }
            cooldown += .5f;
        }
    } else {
        cloneRequested = false;
    }
}

void Perekop::onRender() {
    if (input.held('R')) return;
    wireboxdraw();
    wireboxes.clear();
}

void Perekop::onExit() {}
