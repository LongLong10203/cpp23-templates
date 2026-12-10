#ifndef DISJOINT_SET_UNION_HPP
#define DISJOINT_SET_UNION_HPP

#include <chrono>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <numeric>
#include <ranges>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

template <std::equality_comparable T = int>
struct disjoint_set_union {
    struct hasher {
        static std::uint64_t mix(std::uint64_t x) {
            static const std::uint64_t seed =
                std::chrono::steady_clock::now().time_since_epoch().count();
            x += seed + 0x9e3779b97f4a7c15;
            x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9;
            x = (x ^ (x >> 27)) * 0x94d049bb133111eb;
            return x ^ (x >> 31);
        }

        template <class U>
        static std::size_t operator()(const U& x) {
            if constexpr (std::integral<U>) {
                return mix(x);
            } else if constexpr (requires { std::tuple_size<U>::value; }) {
                std::uint64_t h = 0;
                std::apply([&](const auto&... part) {
                    ((h = mix(h ^ hasher{}(part))), ...);
                }, x);
                return h;
            } else {
                return mix(std::hash<U>{}(x));
            }
        }
    };

    int comps = 0;

    disjoint_set_union() = default;

    disjoint_set_union(int n) requires std::signed_integral<T>
        : comps(n), dense(n), parent(n, -1), ids(n) {
        std::iota(ids.begin(), ids.end(), 0);
    }

    T find(const T& x) { return ids[root(index(x))]; }
    bool same(const T& a, const T& b) { return root(index(a)) == root(index(b)); }
    int size(const T& x) { return -parent[root(index(x))]; }
    std::size_t size() const noexcept { return parent.size(); }

    bool join(const T& a, const T& b) {
        int u = root(index(a));
        int v = root(index(b));
        if (u == v) return false;
        if (parent[u] > parent[v]) std::swap(u, v);
        parent[u] += parent[v];
        parent[v] = u;
        comps--;
        return true;
    }

    std::vector<std::vector<T>> groups() {
        std::vector<std::vector<T>> g(size());
        for (std::size_t v = 0; v < ids.size(); ++v) {
            g[root(static_cast<int>(v))].push_back(ids[v]);
        }
        std::erase_if(g, std::ranges::empty);
        return g;
    }

private:
    int dense = 0;
    std::vector<int> parent;
    std::vector<T> ids;
    std::unordered_map<T, int, hasher> pos;

    int index(const T& x) {
        if constexpr (std::signed_integral<T>) {
            if (x >= 0 && x < dense) return x;
        }
        auto [it, added] = pos.try_emplace(x, size());
        if (added) {
            parent.push_back(-1);
            ids.push_back(x);
            comps++;
        }
        return it->second;
    }

    int root(int v) {
        if (parent[v] < 0) return v;
        return parent[v] = root(parent[v]);
    }
};

#endif // DISJOINT_SET_UNION_HPP
