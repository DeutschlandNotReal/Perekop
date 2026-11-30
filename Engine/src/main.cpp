#include "./internal.hpp"

#define CGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION

#include <PK/tick.hpp>
#include <PK/context.hpp>
#include <PK/Util/file.hpp>
#include <PK/Render/Mesh.hpp>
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
        
            Perekop::ModelBVH.construct({
                ModelHandle::items.begin(), 
                ModelHandle::items.end()
            });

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

const ModelBVH& Perekop::getModelBVH() noexcept {
    return Perekop::ModelBVH;
}

rayresult Perekop::raycast(ray ray, pk::vector<u32>* trace) noexcept {
    return Perekop::ModelBVH.cast(ray, trace);
}