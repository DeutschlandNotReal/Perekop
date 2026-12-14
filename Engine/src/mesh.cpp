#include <PK/Util/file.hpp>
#include <PK/Render/mesh.hpp>
#include <PK/Physics/body.hpp>
#include <PK/Math/extra.hpp>

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stb_image.h>
#include <utility>

using namespace pk;
using std::string_view;
using std::string;

bool Mesh::loaded() const noexcept {
     return VBO.getIndex() && EBO.getIndex(); 
}

void Mesh::synctraits() noexcept {
    inertia = vec3{0.f};
    vector<BVH<Triangle>::item> triangles;

    u32 count = ind.empty() ? vtx.size() / 3 : ind.size() / 3;
    triangles.reserve(count);
    for (u32 i{0}; i < count; ++i) {
        u32 a = ind.empty() ? i * 3 : ind[i * 3];
        u32 b = ind.empty() ? i * 3 + 1 : ind[i * 3 + 1];
        u32 c = ind.empty() ? i * 3 + 2 : ind[i * 3 + 2];
        if (a >= vtx.size() || b >= vtx.size() || c >= vtx.size())
            continue;

        AABB bounds = AABB::fromPoint(vtx[a].pos);
        bounds = AABB::merge(bounds, AABB::fromPoint(vtx[b].pos));
        bounds = AABB::merge(bounds, AABB::fromPoint(vtx[c].pos));
        triangles.emplace(BVH<Triangle>::item{.value = {a, b, c}, .bounds = bounds});
    }

    bvh.construct({triangles.begin(), triangles.end()});

    if (vtx.size()) {
        vec3 l, h;
        l = h  = vtx[0].pos;

        for (u32 vid{1}; vid < vtx.size(); vid++) {
            vec3 p = vtx[vid].pos;
            l = min(l, p);
            h = max(h, p);
        }

        bounds = {.min = l, .max = h};
        inertia = inverseInertia(vtx);
    }
}
void Mesh::load() {
    if (loaded()) return;

    VBO = Buffer::create();
    EBO = Buffer::create();
 
    VBO.upload(BufferTar::array,   BufferUse::staticUsage, vtx);
    EBO.upload(BufferTar::element, BufferUse::staticUsage, ind);
}

void Mesh::unload() {
    EBO={}, VBO={};
}

Mesh::Mesh(Mesh&& b) noexcept: 
    VBO(std::move(b.VBO)),
    EBO(std::move(b.EBO)),
    material(b.material),
    vtx(std::move(b.vtx)),
    ind(std::move(b.ind)),
    bvh(std::move(b.bvh)),
    tag(std::move(b.tag)),
    bounds(b.bounds),
    inertia(b.inertia)
{}

Mesh& Mesh::operator=(Mesh&& b) noexcept {
    if (this == &b) return *this;

    this->~Mesh();
    new (this) Mesh(std::move(b));
    
    return *this;
}