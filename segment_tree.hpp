#ifndef SEGMENT_TREE_HPP
#define SEGMENT_TREE_HPP

#include <concepts>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <ranges>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <vector>

template <class T, auto F>
    requires(std::regular_invocable<decltype(F), const T&, const T&> &&
             std::convertible_to<std::invoke_result_t<decltype(F), const T&, const T&>, T>)
struct segment_tree {
    class proxy {
        segment_tree& tree;
        std::size_t i;

    public:
        proxy(segment_tree& t, std::size_t idx) : tree(t), i(idx) { tree.check(i, i); }
        proxy(const proxy&) = default;

        operator const T&() const { return tree.nodes[tree.n + i]; }
        proxy& operator+=(const T& k) { return *this = T(*this) + k; }
        proxy& operator-=(const T& k) { return *this = T(*this) - k; }
        proxy& operator++() { return *this += T(1); }
        proxy& operator--() { return *this -= T(1); }
        proxy& operator=(const proxy& o) { return *this = T(o); }
        proxy& operator=(const T& v) { tree.assign(i, v); return *this; }

        T operator++(int) {
            T old = *this;
            ++*this;
            return old;
        }
        T operator--(int) {
            T old = *this;
            --*this;
            return old;
        }
    };

    segment_tree() = default;
    explicit segment_tree(std::size_t n, const T& v = T{}) : segment_tree(std::views::repeat(v, n)) {}
    segment_tree(std::initializer_list<T> a) : segment_tree(std::span(a)) {}

    template <std::ranges::forward_range R>
        requires std::convertible_to<std::ranges::range_reference_t<R>, T>
    explicit segment_tree(R&& a)
        : n(static_cast<std::size_t>(std::ranges::distance(a))), nodes(2 * n) {
        for (std::size_t i = n; auto&& x : a) nodes[i++] = static_cast<T>(x);
        for (std::size_t i = n; i-- > 1;) nodes[i] = combine(nodes[2 * i], nodes[2 * i + 1]);
    }

    std::size_t size() const noexcept { return n; }
    bool empty() const noexcept { return n == 0; }

    proxy operator[](std::size_t i) { return {*this, i}; }
    const T& operator[](std::size_t i) const { check(i, i); return nodes[n + i]; }
    T operator[](std::size_t l, std::size_t r) const { check(l, r); return query(n + l, n + r); }

private:
    std::size_t n = 0;
    std::vector<T> nodes;

    static T combine(const T& a, const T& b) { return std::invoke(F, a, b); }

    void check(std::size_t l, std::size_t r) const {
        if (l > r) throw std::invalid_argument("segment_tree: l > r");
        if (r >= n) throw std::out_of_range("segment_tree: r >= size()");
    }

    void assign(std::size_t p, const T& v) {
        nodes[p += n] = v;
        for (p >>= 1; p > 0; p >>= 1) nodes[p] = combine(nodes[2 * p], nodes[2 * p + 1]);
    }

    T query(std::size_t lo, std::size_t hi) const {
        if (lo == hi) return nodes[lo];
        T left = nodes[lo], right = nodes[hi];
        for (++lo; lo < hi; lo >>= 1, hi >>= 1) {
            if (lo & 1) left = combine(left, nodes[lo++]);
            if (hi & 1) right = combine(nodes[--hi], right);
        }
        return combine(left, right);
    }
};

#endif // SEGMENT_TREE_HPP
