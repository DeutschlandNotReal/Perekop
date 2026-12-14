#include <PK/Render/mesh.hpp>
#include <PK/Core/stack.hpp>

using namespace pk;

namespace {
    using trianglePoints = array<vec3, 3>;
    using triangleItem = BVH<Mesh::Triangle>::item;

    struct triangle {
        trianglePoints points, edges;
        vec3 normal;
        AABB bounds;
    };

    f32 intersect(ray r, const Mesh& mesh, const Mesh::Triangle& triangle) noexcept {
        vec3 a = mesh.vtx[triangle.a].pos;
        vec3 edge0 = mesh.vtx[triangle.b].pos - a;
        vec3 edge1 = mesh.vtx[triangle.c].pos - a;
        vec3 p = cross(r.dir, edge1);
        f32 determinant = dot(edge0, p);
        if (glm::abs(determinant) < 1e-8f) return -1.f;

        f32 inverse = 1.f / determinant;
        vec3 fromA = r.pos - a;
        f32 u = dot(fromA, p) * inverse;
        if (u < 0.f || u > 1.f) return -1.f;

        vec3 q = cross(fromA, edge0);
        f32 v = dot(r.dir, q) * inverse;
        if (v < 0.f || u + v > 1.f) return -1.f;

        f32 distance = dot(edge1, q) * inverse;
        return distance >= 0.f ? distance : -1.f;
    }

    AABB transformBounds(AABB bounds, vec3 offset, mat3 transform) noexcept {
        return AABB::fromExtent(
            offset + transform * bounds.getCentre(),
            abs(transform) * bounds.getExtent()
        );
    }

    bool separated(vec3 axis, const trianglePoints& a, const trianglePoints& b) noexcept {
        f32 length2 = dot(axis, axis);
        if (length2 < 1e-12f) return false;

        f32 amin = dot(a[0], axis), amax = amin;
        f32 bmin = dot(b[0], axis), bmax = bmin;
        for (u32 i{1}; i < 3; ++i) {
            f32 pa = dot(a[i], axis), pb = dot(b[i], axis);
            amin = glm::min(amin, pa);
            amax = glm::max(amax, pa);
            bmin = glm::min(bmin, pb);
            bmax = glm::max(bmax, pb);
        }

        f32 gapA = bmin - amax, gapB = amin - bmax;
        return (gapA > 0.f && gapA * gapA > 1e-10f * length2) ||
               (gapB > 0.f && gapB * gapB > 1e-10f * length2);
    }

    triangle getTriangle(
        const Mesh& mesh, const triangleItem& item,
        mat3 transform = mat3{1.f}, vec3 offset = vec3{0.f}
    ) noexcept {
        const Mesh::Triangle& indices = item.value;
        trianglePoints points{
            offset + transform * mesh.vtx[indices.a].pos,
            offset + transform * mesh.vtx[indices.b].pos,
            offset + transform * mesh.vtx[indices.c].pos
        };
        trianglePoints edges{
            points[1] - points[0],
            points[2] - points[1],
            points[0] - points[2]
        };
        return {points, edges, cross(edges[0], edges[1]), transformBounds(item.bounds, offset, transform)};
    }

    bool intersects(const triangle& a, const triangle& b) noexcept {
        if (!b.bounds.intersects(a.bounds) ||
            separated(a.normal, a.points, b.points) ||
            separated(b.normal, a.points, b.points))
            return false;

        for (vec3 edge : a.edges)
            if (separated(cross(a.normal, edge), a.points, b.points))
                return false;
        for (vec3 edge : b.edges)
            if (separated(cross(b.normal, edge), a.points, b.points))
                return false;
        for (vec3 edgeA : a.edges)
            for (vec3 edgeB : b.edges)
                if (separated(cross(edgeA, edgeB), a.points, b.points))
                    return false;

        return true;
    }
}

f32 Mesh::raycast(ray r, vector<u32>* traceback) const noexcept {
    return bvh.cast(r, [this](const Triangle& triangle, ray ray) {
        return intersect(ray, *this, triangle);
    }, traceback).dst;
}

bool Mesh::intersects(
    const Mesh& other, Transform space, vec3 scale,
    Transform otherSpace, vec3 otherScale
) const noexcept {
    auto nodesA = bvh.getNodes();
    auto nodesB = other.bvh.getNodes();
    auto trianglesA = bvh.getItems();
    auto trianglesB = other.bvh.getItems();
    if (nodesA.size() == 0 || nodesB.size() == 0 ||
        glm::abs(scale.x) < 1e-8f || glm::abs(scale.y) < 1e-8f || glm::abs(scale.z) < 1e-8f ||
        glm::abs(otherScale.x) < 1e-8f || glm::abs(otherScale.y) < 1e-8f || glm::abs(otherScale.z) < 1e-8f)
        return false;

    quat invRot = conjugate(otherSpace.rot);
    vec3 invScale = 1.f / otherScale;
    mat3 rotation = mat3_cast(invRot * space.rot);
    mat3 relative{
        invScale * (rotation[0] * scale.x),
        invScale * (rotation[1] * scale.y),
        invScale * (rotation[2] * scale.z)
    };
    vec3 offset = (invRot * (space.pos - otherSpace.pos)) * invScale;

    struct pair { u32 a, b; };
    stack<pair, 128> pending;
    pending.push(0, 0);

    while (pending.size()) {
        auto [idA, idB] = pending.pop();
        const auto& nodeA = nodesA[idA];
        const auto& nodeB = nodesB[idB];
        if (!nodeB.bounds.intersects(transformBounds(nodeA.bounds, offset, relative)))
            continue;

        if (nodeA.leaf && nodeB.leaf) {
            for (u32 i{nodeA.lhs}; i < nodeA.rhs; ++i) {
                triangle a = getTriangle(*this, trianglesA[i], relative, offset);
                for (u32 j{nodeB.lhs}; j < nodeB.rhs; ++j) {
                    triangle b = getTriangle(other, trianglesB[j]);
                    if (::intersects(a, b))
                        return true;
                }
            }
            continue;
        }

        if (nodeB.leaf || (!nodeA.leaf && nodeA.count >= nodeB.count)) {
            pending.push(nodeA.rhs, idB);
            pending.push(nodeA.lhs, idB);
        } else {
            pending.push(idA, nodeB.rhs);
            pending.push(idA, nodeB.lhs);
        }
    }

    return false;
}
