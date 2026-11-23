#pragma once
#include <PK/Math/number.hpp>

namespace Perekop {
    inline f32 fps{240};

    void onInit();
    void onStep(f32 dt);
    void onRender();
    void onExit();
}