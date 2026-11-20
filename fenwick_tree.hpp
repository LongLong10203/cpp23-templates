#ifndef FENWICK_TREE_HPP
#define FENWICK_TREE_HPP

#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <ranges>
#include <span>
#include <stdexcept>
#include <vector>

template <class T>
struct fenwick_tree {
    class proxy {
        fenwick_tree& tree;
        std::size_t i;

    public:
        proxy(fenwick_tree& t, std::size_t idx) : tree(t), i(idx) { tree.check(i, i); }
        proxy(const proxy&) = default;

        operator T() const { return tree.sum(i, i); }
        proxy& operator+=(const T& k) { tree.add(i, k); return *this; }
        proxy& operator-=(const T& k) { tree.add(i, -k); return *this; }
        proxy& operator++() { return *this += T(1); }
        proxy& operator--() { return *this -= T(1); }
        proxy& operator=(const proxy& o) { return *this = T(o); }
        proxy& operator=(const T& v) { return *this += v - T(*this); }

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

    fenwick_tree() = default;
    explicit fenwick_tree(std::size_t n) : nodes(n) {}
    fenwick_tree(std::initializer_list<T> a) : fenwick_tree(std::span(a)) {}

    template <std::ranges::forward_range R>
        requires std::convertible_to<std::ranges::range_reference_t<R>, T>
    explicit fenwick_tree(R&& a) : nodes(static_cast<std::size_t>(std::ranges::distance(a))) {
        for (std::size_t i = 0; const T x : a) {
            nodes[i] += x;
            if (std::size_t j = i | (i + 1); j < nodes.size()) nodes[j] += nodes[i];
            ++i;
        }
    }

    std::size_t size() const noexcept { return nodes.size(); }
    bool empty() const noexcept { return nodes.empty(); }

    proxy operator[](std::size_t i) { return {*this, i}; }
    T operator[](std::size_t i) const { return (*this)[i, i]; }
    T operator[](std::size_t l, std::size_t r) const { check(l, r); return sum(l, r); }

private:
    std::vector<T> nodes;

    void check(std::size_t l, std::size_t r) const {
        if (l > r) throw std::invalid_argument("fenwick_tree: l > r");
        if (r >= nodes.size()) throw std::out_of_range("fenwick_tree: r >= size()");
    }

    T prefix(std::size_t p) const {
        T s{};
        for (; p > 0; p &= p - 1) s += nodes[p - 1];
        return s;
    }

    void add(std::size_t p, const T& v) {
        for (; p < nodes.size(); p |= p + 1) nodes[p] += v;
    }

    T sum(std::size_t l, std::size_t r) const { return prefix(r + 1) - prefix(l); }
};

#endif // FENWICK_TREE_HPP
