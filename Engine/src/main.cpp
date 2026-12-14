#include "./internal.hpp"

#define CGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION

#include <PK/tick.hpp>
#include <PK/context.hpp>
#include <PK/Util/file.hpp>
#include <PK/Render/mesh.hpp>
#include <PK/Render/window.hpp>
#include <PK/Util/time.hpp>

#include <stb_image.h>
#include <cgltf.h>
#include <glad/glad.h>
#include <glfw/glfw3.h>

using namespace pk;

void init() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    Perekop::window = Window::create(720, 480, "Perekop");
    glfwMakeContextCurrent(Perekop::window);
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);
    glfwSwapInterval(1);

    Perekop::scene = Scene::create();
    Perekop::scene.window = &Perekop::window;

    Perekop::window.show();;
    Perekop::initRender();
    Perekop::initDrawer();

    Perekop::window.onRefresh.bind(Perekop::stepDrawer);
    Perekop::onInit();
}

i32 main() {
    init();

    time::Tracker<f32, 4> timer;
    constexpr i32 maxSteps{4};
    f32 dt = 1.f / Perekop::fps;

    timer.begin();
    while (!Perekop::window.closing()) {
        if (timer.elapsed() >= dt) {     
            glfwPollEvents();
            f32 fdt = timer.delta();

            i32 ticks = pk::min((i32)(fdt / dt), maxSteps);
        
            for (i32 i{0}; i < ticks; ++i) {
                Perekop::stepPhysics(dt);
                Perekop::onStep(dt);
            }

            Perekop::stepDrawer();
        };

        time::sleepms(1);
    }

    Perekop::onExit(); 
    Perekop::window.exit();
    glfwTerminate();
    return 0;
}

const BVH<ModelID>& Perekop::getModelBVH() noexcept {
    return Perekop::modelBVH;
}

rayresult Perekop::raycast(ray ray, pk::vector<u32>* trace) noexcept {
    return Perekop::modelBVH.cast(ray, [](ModelID id, pk::ray r) {
        ModelHandle* model = id;
        if (!model) return -1.f;

        vec3 scale = model->scale;
        if (glm::abs(scale.x) < 1e-8f || glm::abs(scale.y) < 1e-8f || glm::abs(scale.z) < 1e-8f)
            return -1.f;

        pk::ray local = r.localray(model->t);
        local.pos /= scale;
        local.dir /= scale;
        if (model->bounds.raycast(local) < 0.f) return -1.f;

        MeshHandle* mesh = model->mesh;
        return mesh ? mesh->raycast(local) : -1.f;
    }, trace);
}