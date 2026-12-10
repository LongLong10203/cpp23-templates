#ifndef IO_HPP
#define IO_HPP

#include <concepts>
#include <iostream>
#include <ranges>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

namespace io_detail {

template <class T>
constexpr bool is_tuple = false;
template <class... Ts>
constexpr bool is_tuple<std::tuple<Ts...>> = true;
template <class T, class U>
constexpr bool is_tuple<std::pair<T, U>> = true;

template <class T>
concept tuple_like = is_tuple<std::remove_cvref_t<T>>;

template <class T>
concept range_like = std::ranges::range<T> && !std::convertible_to<T, std::string_view>;

}  // namespace io_detail

#ifdef __SIZEOF_INT128__
template <class T>
    requires std::same_as<T, __int128_t> || std::same_as<T, __uint128_t>
std::istream& operator>>(std::istream& is, T& x) {
    std::string s; is >> s;
    __uint128_t u = 0;
    for (char c : s) if ('0' <= c && c <= '9') u = u * 10 + unsigned(c - '0');
    x = T(s[0] == '-' ? -u : u);
    return is;
}

inline std::ostream& operator<<(std::ostream& os, __uint128_t x) {
    char buf[40], *p = std::end(buf);
    do *--p = char('0' + x % 10); while (x /= 10);
    return os << std::string_view(p, std::end(buf));
}

inline std::ostream& operator<<(std::ostream& os, __int128_t x) {
    return x < 0 ? os << '-' << -__uint128_t(x) : os << __uint128_t(x);
}
#endif

template <class T>
    requires io_detail::range_like<T> || io_detail::tuple_like<T>
std::istream& operator>>(std::istream& is, T& x) {
    if constexpr (io_detail::tuple_like<T>) {
        std::apply([&is](auto&... xs) { ((is >> xs), ...); }, x);
    } else {
        for (auto&& e : x) {
            if constexpr (requires { is >> e; }) is >> e;
            else if (std::ranges::range_value_t<T> v; is >> v) e = v;
        }
    }
    return is;
}

template <std::ranges::view V>
std::istream& operator>>(std::istream& is, V&& v) {
    return is >> v;
}

template <class T>
    requires io_detail::range_like<const T> || io_detail::tuple_like<T>
std::ostream& operator<<(std::ostream& os, const T& x) {
    const char* sep = "";
    if constexpr (io_detail::tuple_like<T>) {
        std::apply([&](const auto&... xs) { ((os << std::exchange(sep, " ") << xs), ...); }, x);
    } else {
        using E = std::ranges::range_value_t<const T>;
        constexpr bool nested = std::ranges::range<E> || io_detail::tuple_like<E>;
        const char* delim = std::same_as<E, char> ? "" : nested ? "\n" : " ";
        for (const auto& e : x) os << std::exchange(sep, delim) << e;
    }
    return os;
}

#endif  // IO_HPP
