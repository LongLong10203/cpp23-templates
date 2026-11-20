#ifndef PREFIX_SUM_2D_HPP
#define PREFIX_SUM_2D_HPP

#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

template <class T>
struct prefix_sum_2d : std::vector<std::vector<T>> {
    using std::vector<std::vector<T>>::operator[];

    prefix_sum_2d() = default;

    template <std::ranges::input_range R>
        requires (!std::same_as<std::remove_cvref_t<R>, prefix_sum_2d> &&
                  std::ranges::input_range<std::ranges::range_reference_t<R>>)
    explicit prefix_sum_2d(R&& a) {
        if constexpr (std::ranges::sized_range<R>)
            this->reserve(std::ranges::size(a));
        for (auto&& row : a) {
            std::vector<T> cur;
            for (T s{}; auto&& x : row)
                cur.push_back(s += x);
            if (!this->empty()) {
                if (cur.size() != this->back().size())
                    throw std::invalid_argument("prefix_sum_2d: rows differ in size");
                for (auto&& [x, y] : std::views::zip(cur, this->back()))
                    x += y;
            }
            this->push_back(std::move(cur));
        }
    }

    template <class F>
        requires std::invocable<F&, std::size_t, std::size_t>
    prefix_sum_2d(std::size_t n, std::size_t m, F&& f)
        : prefix_sum_2d(std::views::iota(0uz, n) | std::views::transform([&](std::size_t i) {
              return std::views::iota(0uz, m) |
                     std::views::transform([&f, i](std::size_t j) { return f(i, j); });
          })) {}

    prefix_sum_2d(std::initializer_list<std::initializer_list<T>> a)
        : prefix_sum_2d(std::views::all(a)) {}

    std::size_t rows() const noexcept { return this->size(); }
    std::size_t cols() const noexcept { return this->empty() ? 0 : this->front().size(); }

    T operator[](std::size_t i, std::size_t j) const { return (*this)[0, 0, i, j]; }

    T operator[](std::size_t r1, std::size_t c1, std::size_t r2, std::size_t c2) const {
        if (r1 > r2) throw std::invalid_argument("prefix_sum_2d: r1 > r2");
        if (c1 > c2) throw std::invalid_argument("prefix_sum_2d: c1 > c2");
        if (r2 >= rows()) throw std::out_of_range("prefix_sum_2d: r2 >= rows()");
        if (c2 >= cols()) throw std::out_of_range("prefix_sum_2d: c2 >= cols()");
        const auto& s = *this;
        return s[r2][c2] - (r1 ? s[r1 - 1][c2] : T{}) - (c1 ? s[r2][c1 - 1] : T{}) +
               (r1 && c1 ? s[r1 - 1][c1 - 1] : T{});
    }
};

template <std::ranges::input_range R>
    requires std::ranges::input_range<std::ranges::range_reference_t<R>>
prefix_sum_2d(R&&) -> prefix_sum_2d<std::ranges::range_value_t<std::ranges::range_reference_t<R>>>;

#endif // PREFIX_SUM_2D_HPP
