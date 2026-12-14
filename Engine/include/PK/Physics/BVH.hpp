#pragma once
#include "./AABB.hpp"
#include <PK/Core/stack.hpp>
#include <PK/Core/vector.hpp>

#include <algorithm>

namespace pk {
    template <typename T>
    class BVH {
        public:
            struct item {
                T value;
                AABB bounds;
            };

            struct node {
                AABB bounds;
                u32 lhs{}, rhs{}, count{};
                bool leaf{false};
            };

            struct rayresult {
                T hit{};
                vec3 pos{0.f};
                f32 dst{inf};

                bool valid() const noexcept { return dst != inf; }
            };

        private:
            vector<item> items;
            vector<node> nodes;

            static constexpr u32 leafSize{4};

            void build() {
                if (items.empty()) return;
                nodes.reserve(items.size());
                build(0, items.size());
            }

            u32 build(u32 begin, u32 end) {
                u32 id = nodes.size();
                nodes.emplace();

                AABB bounds = items[begin].bounds;
                vec3 lo = bounds.getCentre(), hi = lo;
                for (u32 i{begin + 1}; i < end; ++i) {
                    bounds = AABB::merge(bounds, items[i].bounds);
                    vec3 centre = items[i].bounds.getCentre();
                    lo = glm::min(lo, centre);
                    hi = glm::max(hi, centre);
                }

                nodes[id].bounds = bounds;
                nodes[id].count = end - begin;
                if (end - begin <= leafSize) {
                    nodes[id].leaf = true;
                    nodes[id].lhs = begin;
                    nodes[id].rhs = end;
                    return id;
                }

                vec3 extent = hi - lo;
                u32 axis = extent.x > extent.y ? (extent.x > extent.z ? 0u : 2u)
                                                : (extent.y > extent.z ? 1u : 2u);
                u32 mid = (begin + end) / 2;
                std::nth_element(
                    items.begin() + begin, items.begin() + mid, items.begin() + end,
                    [axis](const item& a, const item& b) {
                        return a.bounds.min[axis] + a.bounds.max[axis]
                             < b.bounds.min[axis] + b.bounds.max[axis];
                    }
                );

                nodes[id].lhs = build(begin, mid);
                nodes[id].rhs = build(mid, end);
                return id;
            }

        public:
            void clear() noexcept {
                items.clear();
                nodes.clear();
            }

            void construct(span<const item> input) {
                clear();
                items.reserve(input.size());
                for (const item& value : input)
                    items.emplace(value);

                build();
            }

            template <typename Source, typename MakeItem>
            void construct(span<const Source> input, MakeItem makeItem) {
                clear();
                items.reserve(input.size());
                for (const Source& value : input)
                    items.emplace(makeItem(value));

                build();
            }

            template <typename Update>
            bool refit(Update update) {
                for (item& value : items)
                    if (!update(value.value, value.bounds))
                        return false;

                for (u32 i{nodes.size()}; i > 0; --i) {
                    node& n = nodes[i - 1];
                    if (n.leaf) {
                        n.bounds = items[n.lhs].bounds;
                        for (u32 j{n.lhs + 1}; j < n.rhs; ++j)
                            n.bounds = AABB::merge(n.bounds, items[j].bounds);
                    } else {
                        n.bounds = AABB::merge(nodes[n.lhs].bounds, nodes[n.rhs].bounds);
                    }
                }

                return true;
            }

            span<const item> getItems() const noexcept {
                return {items.begin(), items.end()};
            }

            span<const node> getNodes() const noexcept {
                return {nodes.begin(), nodes.end()};
            }

            span<const item*> query(AABB bounds) const noexcept {
                static thread_local vector<const item*> out;
                out.clear();

                stack<u32, 128> pending;
                if (!nodes.empty()) pending.push(0);

                while (pending.size()) {
                    const node& n = nodes[pending.pop()];
                    if (!n.bounds.intersects(bounds)) continue;

                    if (n.leaf) {
                        for (u32 i{n.lhs}; i < n.rhs; ++i)
                            if (items[i].bounds.intersects(bounds))
                                out.emplace(&items[i]);
                    } else {
                        pending.push(n.rhs);
                        pending.push(n.lhs);
                    }
                }

                return {out.begin(), out.end()};
            }

            template <typename Intersect>
            rayresult cast(ray r, Intersect intersect, vector<u32>* traceback = nullptr) const noexcept {
                rayresult result;
                if (nodes.empty()) return result;

                struct record { u32 id; f32 distance; };
                stack<record, 128> pending;
                vec3 invdir = rcp(r.dir);
                auto push = [&](record value) {
                    pending.push(value);
                    if (traceback) traceback->push(value.id);
                };

                f32 rootDistance = nodes[0].bounds.raycast(r, invdir);
                if (rootDistance < 0.f) return result;
                push({0, rootDistance});

                while (pending.size()) {
                    auto [id, entry] = pending.pop();
                    if (entry > result.dst) continue;

                    const node& n = nodes[id];
                    if (n.leaf) {
                        for (u32 i{n.lhs}; i < n.rhs; ++i) {
                            if (items[i].bounds.raycast(r, invdir) < 0.f) continue;
                            f32 distance = intersect(items[i].value, r);
                            if (distance < 0.f || distance >= result.dst) continue;

                            result.dst = distance;
                            result.hit = items[i].value;
                        }
                        continue;
                    }

                    f32 left = nodes[n.lhs].bounds.raycast(r, invdir);
                    f32 right = nodes[n.rhs].bounds.raycast(r, invdir);
                    if (left >= 0.f && right >= 0.f) {
                        if (left < right) {
                            push({n.rhs, right});
                            push({n.lhs, left});
                        } else {
                            push({n.lhs, left});
                            push({n.rhs, right});
                        }
                    } else if (left >= 0.f) {
                        push({n.lhs, left});
                    } else if (right >= 0.f) {
                        push({n.rhs, right});
                    }
                }

                if (result.dst != inf) result.pos = r.pos + r.dir * result.dst;
                return result;
            }
    };
}
