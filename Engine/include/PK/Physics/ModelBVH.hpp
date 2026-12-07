#pragma once
#include "./model.hpp"
#include "./ray.hpp"
#include "./AABB.hpp"
#include <PK/Core/vector.hpp>
#include <PK/Core/stack.hpp>

namespace pk {
    class ModelBVH {
        public:
            struct node {
                AABB bounds;
                i32 
                    leaf: 1,
                    lhs:  31,
                    rhs:  31;
            };

            struct rayresult { 
                ModelID hit; 
                vec3 pos; 
                f32 dst;

                bool valid() const noexcept { return (bool) hit && dst != inf; }
            };

            class iterator {
                ModelBVH* bvh;
                array<i32, 50> nodestack; i32 nodeptr{0};

                public:
                    iterator(ModelBVH*) noexcept;
                    iterator(const ModelBVH*) noexcept;

                    auto& operator*(this auto&& v) noexcept;
                    iterator& operator++() noexcept;
                    bool operator==(bool) noexcept;
            };

            friend iterator;
        private:
            struct item { ModelID id; AABB bounds; };

            vector<item> items;
            vector<node> nodes;

        public:
            iterator begin() noexcept { return {this}; }
            const iterator begin() const noexcept { return {this}; }
            bool end() const noexcept;

            void construct(span<ModelHandle> handles);
            void clear() noexcept;
            
            const span<item> getNodeItems(u32 nid) const noexcept {
                const node& node = nodes[nid];
                return node.leaf ? span<item>{} : span<item>{&items[node.rhs], &items[node.lhs]};
            }
            
            const span<node> getNodes() const noexcept { return nodes; }
            span<ModelID>    query(AABB bounds) const noexcept;
            rayresult        cast(ray, vector<u32> *traceback = nullptr) const noexcept;
    };
}
 