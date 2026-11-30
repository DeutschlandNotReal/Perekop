#include <PK/Physics/ModelBVH.hpp>
#include <PK/Core/stack.hpp>

#include <algorithm>

using namespace pk;

namespace {
    constexpr i32 leafSize{4};
    constexpr f32 noHit{1e30f};

    f32 enter(const AABB& box, vec3 o, vec3 inv, f32 tmax) noexcept {
        vec3 a = (box.min - o) * inv, b = (box.max - o) * inv;
        vec3 lo = glm::min(a, b), hi = glm::max(a, b);

        f32 tn = pk::max(lo.x, lo.y, lo.z, 0.f);
        f32 tf = pk::min(hi.x, hi.y, hi.z, tmax);

        return tn <= tf ? tn : -1.f;
    }
}

void ModelBVH::clear() noexcept {
    items.clear();
    nodes.clear();
}

void ModelBVH::construct(span<ModelHandle> handles) {
    clear();
    items.reserve(handles.size());

    for (const ModelHandle& model : handles)
        items.emplace(item{model.getID(), model.bounds.transform(model.t, model.scale)});

    if (items.empty()) return;

    nodes.reserve(items.size());

    auto build = [&](auto&& self, i32 i, i32 j) -> i32 {
        i32 id = nodes.size();
        nodes.emplace();

        AABB box = items[i].bounds;
        vec3 lo = box.getCentre(), hi = lo;

        for (i32 k{i + 1}; k < j; ++k) {
            const AABB& b = items[k].bounds;
            vec3 c = b.getCentre();

            box = AABB::merge(box, b);
            lo  = glm::min(lo, c);
            hi  = glm::max(hi, c);
        }

        nodes[id].bounds = box;

        if (j - i <= leafSize) {
            nodes[id].leaf = true;
            nodes[id].lhs  = i;
            nodes[id].rhs  = j;
            return id;
        }

        vec3 e = hi - lo;
        i32 axis = e.x > e.y ? (e.x > e.z ? 0 : 2) : (e.y > e.z ? 1 : 2);
        i32 mid  = (i + j) / 2;

        std::nth_element(
            items.begin() + i, items.begin() + mid, items.begin() + j,
            [axis](const item& a, const item& b) {
                return a.bounds.min[axis] + a.bounds.max[axis] < b.bounds.min[axis] + b.bounds.max[axis];
            }
        );

        i32 l = self(self, i, mid);
        i32 r = self(self, mid, j);

        nodes[id].lhs = l;
        nodes[id].rhs = r;

        return id;
    };

    build(build, 0, items.size());
}

span<ModelID> ModelBVH::query(AABB bounds) const noexcept {
    static thread_local vector<ModelID> out;
    out.clear();

    stack<i32, 128> stack;
    if (!nodes.empty()) stack.push(0);

    while (stack.size()) {
        const node& n = nodes[stack.pop()];
        if (!n.bounds.intersects(bounds)) continue;

        if (n.leaf) {
            for (i32 k{n.lhs}; k < n.rhs; ++k)
                if (items[k].bounds.intersects(bounds)) out.emplace(items[k].id);
            continue;
        }

        stack.push(n.rhs);
        stack.push(n.lhs);
    }

    pk::success(std::format("Murked {} BVH nodes", stack.size()));

    return span<ModelID>{out.begin(), out.end()};
}


ModelBVH::rayresult ModelBVH::cast(ray r, vector<u32>* traceback) const noexcept {
    rayresult result {.dst = std::numeric_limits<float>::infinity()};

    if (nodes.empty()) return {.dst = -1.f};
    vec3 invdir = rcp(r.dir);

    
    struct record { ModelID id; f32 t; };
    stack<record, 128> querystack;

    f32 t0 = nodes[0].bounds.raycast(r, invdir);
    if (t0 >= 0.f) querystack.push(0, t0);

    while (querystack.size()) {
        auto [id, t] = querystack.pop();
        if (t > result.dst) continue;

        const node& n = nodes[id];

        static auto push = [&](record rec){ querystack.push(rec); if (traceback) traceback->push(rec.id); };

        if (n.leaf) {
            for (i32 k{n.lhs}; k < n.rhs; ++k) {
                f32 td = items[k].bounds.raycast(r, invdir);
                if (td < 0.f) continue;

                result.dst = td;
                result.hit = items[k].id;
            }
            continue;
        }

        f32 tl = nodes[n.lhs].bounds.raycast(r, invdir);
        f32 tr = nodes[n.rhs].bounds.raycast(r, invdir);

        record rec0 = {n.rhs, tr}, rec1 = {n.lhs, tl};
        if (rec0.t < rec1.t) std::swap(rec0, rec1);

            
        if (rec0.t >= 0.f) push(rec0);
        if (rec1.t >= 0.f) push(rec1);
    }

    if (result.dst >= 0.f) result.pos = r.pos + r.dir * result.dst;

    if (result.dst == std::numeric_limits<float>::infinity()) return {.dst = -1.f};
    return result;
    
}

ModelBVH::iterator::iterator(ModelBVH* bvh) noexcept : bvh{bvh} {
    if (!bvh->nodes.empty())
        nodestack[nodeptr++] = 0;
}

ModelBVH::iterator::iterator(const ModelBVH* bvh) noexcept
    : iterator{const_cast<ModelBVH*>(bvh)} {}

auto& ModelBVH::iterator::operator*(this auto&& v) noexcept {
    return v.bvh->nodes[v.nodestack[v.nodeptr - 1]];
}

ModelBVH::iterator& ModelBVH::iterator::operator++() noexcept {
    if (!nodeptr) return *this;

    const node& n = bvh->nodes[nodestack[--nodeptr]];

    if (!n.leaf) {
        nodestack[nodeptr++] = n.rhs;
        nodestack[nodeptr++] = n.lhs;
    }

    return *this;
}

bool ModelBVH::iterator::operator==(bool end) noexcept {
    return (nodeptr == 0) == end;
}

bool ModelBVH::end() const noexcept {
    return nodes.empty();
}