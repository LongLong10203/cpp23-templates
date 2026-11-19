#ifndef LAZY_SEGMENT_TREE_HPP
#define LAZY_SEGMENT_TREE_HPP

#include <bit>
#include <concepts>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <vector>

namespace lazy_segment_tree_detail {

struct assignment {};

template <auto G, class R, class... Args>
concept returns = std::regular_invocable<decltype(G), const Args&...> &&
                  std::convertible_to<std::invoke_result_t<decltype(G), const Args&...>, R>;

template <class T, class U, auto A, auto C>
concept assigns = std::same_as<T, U> &&
                  std::same_as<std::remove_cv_t<decltype(A)>, assignment> &&
                  std::same_as<std::remove_cv_t<decltype(C)>, assignment>;

}

template <class T, auto F, class U = T, auto A = lazy_segment_tree_detail::assignment{},
          auto C = lazy_segment_tree_detail::assignment{}>
    requires(lazy_segment_tree_detail::returns<F, T, T, T> &&
             (lazy_segment_tree_detail::assigns<T, U, A, C> ||
              (lazy_segment_tree_detail::returns<C, U, U, U> &&
               (lazy_segment_tree_detail::returns<A, T, T, U> ||
                lazy_segment_tree_detail::returns<A, T, T, U, std::size_t>))))
struct lazy_segment_tree {
    class proxy {
        lazy_segment_tree& tree;
        std::size_t i;

    public:
        proxy(lazy_segment_tree& t, std::size_t idx) : tree(t), i(idx) { tree.check(i, i); }
        proxy(const proxy&) = default;

        operator const T&() const { return tree.get(i); }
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

    lazy_segment_tree() = default;
    explicit lazy_segment_tree(std::size_t n, const T& v = T{})
        : lazy_segment_tree(std::views::repeat(v, n)) {}
    lazy_segment_tree(std::initializer_list<T> a) : lazy_segment_tree(std::span(a)) {}

    template <std::ranges::forward_range R>
        requires std::convertible_to<std::ranges::range_reference_t<R>, T>
    explicit lazy_segment_tree(R&& a)
        : n(static_cast<std::size_t>(std::ranges::distance(a))), m(std::bit_ceil(n)),
          log(static_cast<std::size_t>(std::countr_zero(m))), nodes(2 * m),
          powers(assigning ? log : 0), tags(m) {
        for (std::size_t i = m; auto&& x : a) nodes[i++] = static_cast<T>(x);
        for (std::size_t h = 1; h <= log; ++h) {
            for (std::size_t k = m >> h; k <= (m + n - 1) >> h; ++k) pull(k, h);
        }
    }

    std::size_t size() const noexcept { return n; }
    bool empty() const noexcept { return n == 0; }

    proxy operator[](std::size_t i) { return {*this, i}; }
    const T& operator[](std::size_t i) const { check(i, i); return get(i); }
    T operator[](std::size_t l, std::size_t r) const { check(l, r); return query(m + l, m + r); }

    void apply(std::size_t l, std::size_t r, const U& u) { check(l, r); update(m + l, m + r + 1, u); }

private:
    static constexpr bool assigning = lazy_segment_tree_detail::assigns<T, U, A, C>;

    std::size_t n = 0, m = 1, log = 0;
    mutable std::vector<T> nodes, powers;
    mutable std::vector<std::optional<U>> tags;

    static T combine(const T& a, const T& b) { return std::invoke(F, a, b); }
    static U compose(const U& a, const U& b) { return std::invoke(C, a, b); }

    static T act(const T& x, const U& u, std::size_t h) {
        if constexpr (lazy_segment_tree_detail::returns<A, T, T, U, std::size_t>) {
            return std::invoke(A, x, u, std::size_t{1} << h);
        } else {
            return std::invoke(A, x, u);
        }
    }

    void check(std::size_t l, std::size_t r) const {
        if (l > r) throw std::invalid_argument("lazy_segment_tree: l > r");
        if (r >= n) throw std::out_of_range("lazy_segment_tree: r >= size()");
    }

    void put(std::size_t k, const U& u, std::size_t h) const {
        nodes[k] = act(nodes[k], u, h);
        if (k < m) tags[k] = tags[k] ? compose(*tags[k], u) : u;
    }

    void fill(std::size_t k, const T& v, const U& u) const {
        nodes[k] = v;
        if (k < m) tags[k] = u;
    }

    void push(std::size_t k, std::size_t h) const {
        if (!tags[k]) return;
        put(2 * k, *tags[k], h - 1);
        put(2 * k + 1, *tags[k], h - 1);
        tags[k].reset();
    }

    void push_path(std::size_t p) const {
        if constexpr (assigning) {
            std::size_t top = log;
            while (top > 0 && !tags[p >> top]) --top;
            if (top == 0) return;
            powers[0] = *tags[p >> top];
            for (std::size_t h = 1; h < top; ++h) powers[h] = combine(powers[h - 1], powers[h - 1]);
            for (std::size_t h = top; h > 0; --h) {
                const std::size_t k = p >> h;
                tags[k].reset();
                fill(2 * k, powers[h - 1], powers[0]);
                fill(2 * k + 1, powers[h - 1], powers[0]);
            }
        } else {
            for (std::size_t h = log; h > 0; --h) push(p >> h, h);
        }
    }

    void pull(std::size_t k, std::size_t h) const {
        const bool both = ((2 * k + 1) << (h - 1)) < m + n;
        nodes[k] = both ? combine(nodes[2 * k], nodes[2 * k + 1]) : nodes[2 * k];
    }

    const T& get(std::size_t i) const {
        push_path(m + i);
        return nodes[m + i];
    }

    void assign(std::size_t i, const T& v) {
        push_path(i += m);
        nodes[i] = v;
        for (std::size_t h = 1; h <= log; ++h) pull(i >> h, h);
    }

    void update(std::size_t lo, std::size_t hi, const U& u) {
        if constexpr (assigning) {
            push_path(lo);
            push_path(hi - 1);
            T v = u;
            for (std::size_t a = lo, b = hi; a < b;) {
                if (a & 1) fill(a++, v, u);
                if (b & 1) fill(--b, v, u);
                if ((a >>= 1) < (b >>= 1)) v = combine(v, v);
            }
        } else {
            for (std::size_t h = log; h > 0; --h) {
                if (((lo >> h) << h) != lo) push(lo >> h, h);
                if (((hi >> h) << h) != hi) push((hi - 1) >> h, h);
            }
            for (std::size_t a = lo, b = hi, h = 0; a < b; a >>= 1, b >>= 1, ++h) {
                if (a & 1) put(a++, u, h);
                if (b & 1) put(--b, u, h);
            }
        }
        for (std::size_t h = 1; h <= log; ++h) {
            if (((lo >> h) << h) != lo) pull(lo >> h, h);
            if (((hi >> h) << h) != hi) pull((hi - 1) >> h, h);
        }
    }

    T query(std::size_t lo, std::size_t hi) const {
        push_path(lo);
        push_path(hi);
        if (lo == hi) return nodes[lo];
        T left = nodes[lo], right = nodes[hi];
        for (++lo; lo < hi; lo >>= 1, hi >>= 1) {
            if (lo & 1) left = combine(left, nodes[lo++]);
            if (hi & 1) right = combine(nodes[--hi], right);
        }
        return combine(left, right);
    }
};

#endif // LAZY_SEGMENT_TREE_HPP
