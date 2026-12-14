#pragma once
#include "./vtxarray.hpp"
#include "./buffer.hpp"

#include <PK/Core/vector.hpp>
#include <PK/Physics/AABB.hpp>
#include <PK/Physics/BVH.hpp>
#include <filesystem>
#include <PK/Core/set.hpp>

namespace pk {
    class Material;

    class Mesh {
        public:
            struct Vertex {
                vec3 pos{0.f}, nor{0.f};
                vec2 uv{0.f};
            };

            struct Triangle {
                u32 a{}, b{}, c{};
            };

            static inline VtxArray VAO;
            Buffer VBO, EBO;
            Material* material{nullptr};

            vector<Vertex> vtx;
            vector<u32> ind;
            BVH<Triangle> bvh;
            i32 tag{0};
            AABB bounds;
            vec3 inertia{0.f};

            void load();
            void unload();
            bool loaded() const noexcept;
    
            void synctraits() noexcept;
            f32 raycast(ray, vector<u32>* = nullptr) const noexcept;
            bool intersects(const Mesh&, Transform, vec3, Transform, vec3) const noexcept;

            Mesh() noexcept = default;
  
            Mesh(Mesh&&) noexcept;
            Mesh& operator=(Mesh&&) noexcept;
    };

    using MeshHandle = handle<Mesh>;
    using MeshID     = SID<Mesh>;
 
    class MeshImporter {
        public:
            struct Data {
                enum Type { MeshType, MatType };
                std::string_view name;
                Type type;
                union {
                    struct { Mesh* ptr; Transform t; } meshdata;
                };
            };

            using callback = std::function<void(Data)>;

            // .glb format
            static void import(const std::filesystem::path&, callback callback) noexcept;
    };
}