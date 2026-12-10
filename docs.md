# Documentation

## Setup

Include the headers you need, then compile with C++23 from the repository root:

```cpp
#include "segment_tree.hpp"
#include <iostream>

int main() {
    // ...
}
```

```sh
clang++ -std=c++23 -O2 -I. main.cpp -o main
```

If `main.cpp` lives elsewhere, point `-I` at this folder. While debugging, add
sanitizers to catch out-of-bounds access and overflow:

```sh
clang++ -std=c++23 -g -fsanitize=address,undefined -I. main.cpp -o main
```

## Conventions

- All indices are zero-based. A range `[l, r]` includes both endpoints and is
  written with the C++23 subscript `x[l, r]`.
- Ranges are checked. `l > r` throws `std::invalid_argument`; an index outside
  the container throws `std::out_of_range`. An uncaught exception stops the
  program and prints the message, so indexing bugs show up immediately.
- On a non-const `fenwick_tree`, `range_fenwick_tree`, `segment_tree` or
  `lazy_segment_tree`, `tree[i]` returns a small proxy object that applies
  writes such as `tree[i] = v`. Read values into `T` (`long long x = tree[i];`),
  not `auto`: `auto x = tree[i]` keeps the proxy, so `x` follows later changes
  and writing to `x` changes the tree. Printing `std::cout << tree[i]` works for
  built-in types; for `mint`, read into a variable first.

## Contents

| Header | Type | Use it for |
|---|---|---|
| `disjoint_set_union.hpp` | `disjoint_set_union<T>` | Merging sets, connectivity, Kruskal |
| `prefix_sum.hpp` | `prefix_sum<T>` | Range sums on data that never changes |
| `prefix_sum_2d.hpp` | `prefix_sum_2d<T>` | Rectangle sums on a grid that never changes |
| `fenwick_tree.hpp` | `fenwick_tree<T>` | Point add or set, range sum |
| `range_fenwick_tree.hpp` | `range_fenwick_tree<T>` | Range add, range sum |
| `segment_tree.hpp` | `segment_tree<T, f>` | Point set, range query for any associative `f` (min, max, gcd, custom nodes) |
| `lazy_segment_tree.hpp` | `lazy_segment_tree<T, f>`, `lazy_segment_tree<T, f, U, apply, compose>` | Range assign with just `T` and `f`; other range updates (add, affine, ...) with `apply` and `compose`; range query |
| `modint.hpp` | `modint<M>`, `mint` | Arithmetic modulo `M` |
| `convolution.hpp` | `convolution` | Multiplying polynomials (FFT or NTT) |
| `io.hpp` | `operator>>`, `operator<<` | Reading and printing containers, pairs, tuples and `__int128` |

## disjoint_set_union.hpp

Union-find with union by size and path compression. Keys are vertices `0` to
`n - 1`, or any hashable value such as strings, pairs, tuples and `mint`.

**Create**

```cpp
disjoint_set_union<> dsu(n);                   // Vertices 0 to n - 1 (signed integer T only).
disjoint_set_union<std::string> names;         // Empty; keys are added on first use.
disjoint_set_union<std::pair<int, int>> cells; // Pairs, tuples and arrays work as keys.
```

**Operations** (amortized nearly constant time)

| Expression | Result |
|---|---|
| `dsu.join(a, b)` | Merges the sets of `a` and `b`; returns `true` if they were separate |
| `dsu.same(a, b)` | Whether `a` and `b` are in the same set |
| `dsu.find(a)` | Representative key of `a`'s set |
| `dsu.size(a)` | Number of keys in `a`'s set |
| `dsu.comps` | Number of sets |
| `dsu.size()` | Number of keys seen so far |
| `dsu.groups()` | Every set, as `std::vector<std::vector<T>>` |

**Example**

```cpp
disjoint_set_union<> dsu(5);
dsu.join(0, 1);
dsu.join(3, 4);
bool connected = dsu.same(0, 1); // true
int count = dsu.size(0);         // 2
int components = dsu.comps;      // 3: {0, 1}, {2}, {3, 4}

disjoint_set_union<std::pair<int, int>> grid;
grid.join({0, 0}, {0, 1});
bool linked = grid.same({0, 1}, {0, 0}); // true
```

Kruskal's minimum spanning tree uses the return value of `join`:

```cpp
std::vector<std::tuple<long long, int, int>> edges; // {weight, u, v}
std::ranges::sort(edges);
disjoint_set_union<> dsu(n);
long long total = 0;
for (auto [w, u, v] : edges) {
    if (dsu.join(u, v)) total += w;
}
```

**Notes**

- Every operation accepts a key it has not seen and adds it as a new
  one-element set, which also increases `comps`.
- With `dsu(n)`, keys outside `0` to `n - 1` still work but go through a hash
  map, so dense ids are faster.
- `find`, `same` and `size(a)` are not `const`, because they compress paths.
- The representative returned by `find` can change after a `join`.

## prefix_sum.hpp

Range sums in O(1) after an O(n) build. The object is a `std::vector<T>` of
inclusive prefix sums.

**Create**

```cpp
std::vector<int> a{2, 4, 6};
prefix_sum<long long> sums(a);        // Sums as long long.
prefix_sum deduced(a);                // Deduces prefix_sum<int> from a.
prefix_sum<long long> listed{2, 4, 6};
```

Any input range works, for example `prefix_sum<long long> p(a | std::views::reverse)`.

**Operations**

| Expression | Result | Time |
|---|---|---|
| `sums[l, r]` | `a[l] + ... + a[r]` | O(1) |
| `sums[i]` | `a[0] + ... + a[i]` | O(1) |
| `sums.back()` | Sum of all elements | O(1) |
| `sums.size()` | Number of elements | O(1) |

**Example**

```cpp
prefix_sum<long long> sums{2, 4, 6};
long long total = sums[1, 2]; // 10
long long prefix = sums[2];   // 12
```

**Notes**

- A deduced `prefix_sum` uses the input's element type. Write
  `prefix_sum<long long>` when totals can overflow `int`.
- The data is fixed. Rebuild after changes, or use `fenwick_tree`.
- `T` needs `+=` and `-`, so `prefix_sum<mint>` works.

## prefix_sum_2d.hpp

Rectangle sums in O(1) after an O(n * m) build. The object is a
`std::vector<std::vector<T>>` of inclusive prefix sums: `sums[i][j]` is the sum
of every `a[x][y]` with `x <= i` and `y <= j`.

**Create**

```cpp
std::vector<std::vector<int>> a{{1, 2, 3}, {4, 5, 6}};
prefix_sum_2d<long long> sums(a);       // Sums as long long.
prefix_sum_2d deduced(a);               // Deduces prefix_sum_2d<int> from a.
prefix_sum_2d<long long> listed{{1, 2, 3}, {4, 5, 6}};
prefix_sum_2d<int> walls(n, m, [&](std::size_t i, std::size_t j) {
    return grid[i][j] == '#';
});                                     // n rows, m columns; cell (i, j) is f(i, j).
```

Any input range of input ranges works, for example
`std::vector<std::array<int, 3>>` or a `std::views::transform` over rows. Every
row must have the same length, or the constructor throws
`std::invalid_argument`.

**Operations**

| Expression | Result | Time |
|---|---|---|
| `sums[r1, c1, r2, c2]` | Sum of `a[i][j]` over `r1 <= i <= r2` and `c1 <= j <= c2` | O(1) |
| `sums[i, j]` | Sum of `a[x][y]` over `x <= i` and `y <= j` | O(1) |
| `sums[i][j]` | Same as `sums[i, j]`, without range checks | O(1) |
| `sums.back().back()` | Sum of all elements | O(1) |
| `sums.rows()`, `sums.cols()` | Number of rows and columns | O(1) |

A rectangle is written as its top-left corner `(r1, c1)` followed by its
bottom-right corner `(r2, c2)`, both included. `r1 > r2` or `c1 > c2` throws
`std::invalid_argument`; `r2 >= rows()` or `c2 >= cols()` throws
`std::out_of_range`.

**Example**

```cpp
prefix_sum_2d<long long> sums{{1, 2, 3},
                              {4, 5, 6},
                              {7, 8, 9}};
long long block = sums[1, 1, 2, 2];   // 5 + 6 + 8 + 9 = 28
long long row = sums[2, 0, 2, 2];     // 7 + 8 + 9 = 24
long long corner = sums[1, 1];        // 1 + 2 + 4 + 5 = 12
long long total = sums.back().back(); // 45
```

Most `#` cells in any `k` by `k` square of a character grid:

```cpp
std::vector<std::string> grid{"#..#", ".##.", "#.##"};
std::size_t n = grid.size(), m = grid[0].size(), k = 2;
prefix_sum_2d<int> walls(n, m, [&](std::size_t i, std::size_t j) {
    return grid[i][j] == '#';
});
int best = 0;
for (std::size_t i = 0; i + k <= n; ++i)
    for (std::size_t j = 0; j + k <= m; ++j)
        best = std::max(best, walls[i, j, i + k - 1, j + k - 1]); // best = 3
```

**Notes**

- A deduced `prefix_sum_2d` uses the input's element type. Write
  `prefix_sum_2d<long long>` when totals can overflow `int`. The function form
  `(n, m, f)` always needs `T` written out, so a `bool` result from `f` is
  summed as `T`.
- Passing a `std::vector<std::string>` directly sums character codes. Use the
  function form to turn cells into numbers, as in the example above.
- The data is fixed. Rebuild after changes.
- `T` needs `+=`, `+` and `-`, so `prefix_sum_2d<mint>` works.
- Memory is `n * m` values, one `std::vector<T>` per row. A 4000 by 4000 grid
  builds in about 20 ms, and 10^6 rectangle queries take about 30 ms.

## fenwick_tree.hpp

Point updates and range sums, each in O(log n).

**Create**

```cpp
fenwick_tree<long long> zeros(n);       // n zeros.
fenwick_tree<long long> listed{1, 2, 3};
fenwick_tree<long long> from_range(a);  // Any forward range, built in O(n).
```

**Operations**

| Expression | Result | Time |
|---|---|---|
| `tree[l, r]` | `a[l] + ... + a[r]` | O(log n) |
| `tree[i] += k`, `tree[i] -= k` | Adds to or subtracts from `a[i]` | O(log n) |
| `++tree[i]`, `tree[i]--` | Adds 1 or subtracts 1 | O(log n) |
| `tree[i] = v` | Sets `a[i]` | O(log n) |
| `T x = tree[i]` | Reads `a[i]` | O(log n) |
| `tree.size()`, `tree.empty()` | Number of elements, whether it is empty | O(1) |

**Example**

```cpp
fenwick_tree<long long> tree{1, 2, 3};
tree[1] += 5;                 // {1, 7, 3}
tree[0] = 4;                  // {4, 7, 3}
long long total = tree[0, 2]; // 14
```

Counting inversions of a permutation `p` of `0` to `n - 1`:

```cpp
fenwick_tree<int> seen(n);
long long inversions = 0;
for (int x : p) {
    if (x + 1 < n) inversions += seen[x + 1, n - 1];
    ++seen[x];
}
```

**Notes**

- `T` needs `+`, `-` and unary `-`, so `fenwick_tree<mint>` works. For min, max
  or other operations without subtraction, use `segment_tree`.
- The tree is not a range, so it cannot be iterated or passed where a range is
  expected. Read single values with `tree[i]`.

## range_fenwick_tree.hpp

Range additions and range sums, each in O(log n).

**Create**

```cpp
range_fenwick_tree<long long> zeros(n);
range_fenwick_tree<long long> listed{1, 2, 3};
range_fenwick_tree<long long> from_range(a);
```

**Operations**

| Expression | Result | Time |
|---|---|---|
| `tree[l, r] += k`, `tree[l, r] -= k` | Adds `k` to or subtracts `k` from every element in `[l, r]` | O(log n) |
| `++tree[l, r]`, `tree[l, r]--` | Adds 1 or subtracts 1 across `[l, r]` | O(log n) |
| `T s = tree[l, r]` | `a[l] + ... + a[r]` | O(log n) |
| `tree[i] += k`, `T x = tree[i]` | Single-element versions | O(log n) |
| `tree[i] = v` | Sets `a[i]` | O(log n) |
| `tree.size()`, `tree.empty()` | Number of elements, whether it is empty | O(1) |

**Example**

```cpp
range_fenwick_tree<long long> tree{1, 2, 3};
tree[0, 2] += 5;              // {6, 7, 8}
tree[0] = 4;                  // {4, 7, 8}
long long total = tree[0, 2]; // 19
long long middle = tree[1];   // 7
```

**Notes**

- Assignment works on single elements only. `tree[l, r] = v` with `l != r`
  throws `std::invalid_argument`.
- Internal values grow to about `n` times the largest element, so use
  `long long` or `mint` even when the sums themselves fit in `int`.

## segment_tree.hpp

`segment_tree<T, f>` answers `f(a[l], a[l + 1], ..., a[r])` for any associative
`f` and supports point updates. It is iterative and uses `2n` values of memory.

**Create**

```cpp
std::vector<int> a{5, 1, 4, 2, 3};
auto f = [](int x, int y) { return std::min(x, y); };

segment_tree<int, f> st(a);           // Any forward range, built in O(n).
segment_tree<int, f> listed{5, 1, 4};
segment_tree<int, f> filled(n, 7);    // n copies of 7; the value defaults to T{}.
segment_tree<int, [](int x, int y) { return x + y; }> sums(a); // Inline lambda.
segment_tree<long long, std::plus<>{}> totals(a);              // Function object.
```

`f` can be a lambda, a function object or a function name. It must:

- take two `T` values (by value or `const T&`) and return something convertible
  to `T`;
- be associative: `f(f(x, y), z) == f(x, f(y, z))`. It does not need to be
  commutative or have an identity element; results are combined left to right;
- not capture anything. A lambda used as a template argument cannot have
  captures, but it can read global variables, such as a modulus read at runtime.

`std::max`, `std::min` and `std::gcd` cannot be passed directly: each is a set of
overloaded function templates, so there is no single function to use. Wrap them
in a lambda, as with `f` above. `std::ranges::max` and `std::ranges::min` are single
function objects and work with Apple Clang, but the standard does not promise
this, so a lambda is the portable choice.

`T` must be default constructible and copyable. A default-constructed
`segment_tree<T, f> st;` is empty, so any index throws; give it a size or values.

**Operations**

| Expression | Result | Time |
|---|---|---|
| `st[l, r]` | `f(a[l], ..., a[r])`, folded left to right | O(log n) |
| `T x = st[i]` | Reads `a[i]` | O(1) |
| `st[i] = v` | Sets `a[i]` | O(log n) |
| `st[i] += k`, `-=`, `++`, `--` | Updates `a[i]` if `T` supports the operator | O(log n) |
| `st.size()`, `st.empty()` | Number of elements, whether it is empty | O(1) |

**Example**

```cpp
std::vector<int> a{5, 1, 4, 2, 3};
auto mn = [](int x, int y) { return std::min(x, y); };
segment_tree<int, mn> st(a);
int low = st[1, 3]; // 1
st[1] = 6;          // {5, 6, 4, 2, 3}
low = st[1, 3];     // 2
```

Custom nodes handle harder queries. Maximum subarray sum, with point updates:

```cpp
struct Node {
    long long sum, best, prefix, suffix;
};
auto merge = [](const Node& l, const Node& r) {
    return Node{l.sum + r.sum,
                std::max({l.best, r.best, l.suffix + r.prefix}),
                std::max(l.prefix, l.sum + r.prefix),
                std::max(r.suffix, r.sum + l.suffix)};
};
auto leaf = [](long long x) { return Node{x, x, x, x}; };

std::vector<long long> a{2, -5, 3, 4, -1};
segment_tree<Node, merge> st(a | std::views::transform(leaf));
long long best = st[0, 4].best; // 7, from 3 + 4
st[1] = leaf(10);               // {2, 10, 3, 4, -1}
best = st[0, 4].best;           // 19, from 2 + 10 + 3 + 4
```

**Notes**

- There are no range updates. Use `lazy_segment_tree` for those, or
  `range_fenwick_tree` for range add with range sum.
- `st[l, r]` returns a `T` directly, so `auto` is safe there. Only `st[i]`
  returns a proxy.

## lazy_segment_tree.hpp

`lazy_segment_tree` applies an update to every element in a range and answers
`f(a[l], ..., a[r])`, both in O(log n). Updates are kept as pending tags and
pushed down only when a query or update needs them. There are two forms:

| Form | Update |
|---|---|
| `lazy_segment_tree<T, f>` | Sets every element in the range to a value |
| `lazy_segment_tree<T, f, U, apply, compose>` | Any update you describe, such as add or an affine map |

`T` and `f` follow the `segment_tree` rules: `f` must be associative, no
function may capture, and `T` must be default constructible and copyable.

**Range assignment: `lazy_segment_tree<T, f>`**

With only `T` and `f`, `st.apply(l, r, v)` sets every element in `[l, r]` to
`v`. The tree works out the rest from `f`: a block of `len` copies of `v`
combines to `f(v, v, ..., v)`, which it builds by repeated doubling. Any `f`
that works in `segment_tree` works here, including custom nodes.

```cpp
auto mn = [](int x, int y) { return std::min(x, y); };
lazy_segment_tree<int, mn> st{5, 3, 8, 6};
st.apply(0, 1, 9);  // {9, 9, 8, 6}
int low = st[0, 2]; // 8
st[3] = 1;          // {9, 9, 8, 1}
low = st[0, 3];     // 1
```

**Other updates: `lazy_segment_tree<T, f, U, apply, compose>`**

| Argument | Meaning |
|---|---|
| `U` | Update type, such as "add 5" |
| `apply(x, u)` or `apply(x, u, len)` | The combined value of a range after `u` is applied to each of its elements, given the old combined value `x` and, if the third parameter is present, the range length `len` |
| `compose(u, v)` | One update with the same effect as `u` followed by `v` |

- `apply` must work from the combined value alone. Adding `u` to every element
  raises a sum by `u * len` and a minimum by `u`. When that is not enough, store
  more in `T`; for example, range add with a sum of squares also needs the
  plain sum.
- `compose(u, v)` means `u` first, then `v`: applying `u` and then `v` must give
  the same value as applying `compose(u, v)`.
- `U` must be copyable, and none of the functions may capture.

```cpp
auto sum = [](long long x, long long y) { return x + y; };
auto add = [](long long x, long long u, std::size_t len) {
    return x + u * static_cast<long long>(len);
};
using tree = lazy_segment_tree<long long, sum, long long, add, sum>;

tree st(a);           // Any forward range, built in O(n).
tree listed{1, 2, 3};
tree filled(n, 0);    // n copies of 0; the value defaults to T{}.
```

Two additions combine into one by adding them, so `sum` also serves as
`compose` here. A `using` alias keeps the long type name short. The
two-argument form has the same constructors.

**Operations** (both forms)

| Expression | Result | Time |
|---|---|---|
| `st.apply(l, r, u)` | Applies `u` to every element in `[l, r]`; the two-argument form sets them to `u` | O(log n) |
| `st[l, r]` | `f(a[l], ..., a[r])`, folded left to right | O(log n) |
| `T x = st[i]` | Reads `a[i]` | O(log n) |
| `st[i] = v` | Sets `a[i]` | O(log n) |
| `st[i] += k`, `-=`, `++`, `--` | Updates `a[i]` if `T` supports the operator | O(log n) |
| `st.size()`, `st.empty()` | Number of elements, whether it is empty | O(1) |

**More examples**

Range add, range sum:

```cpp
auto sum = [](long long x, long long y) { return x + y; };
auto add = [](long long x, long long u, std::size_t len) {
    return x + u * static_cast<long long>(len);
};
lazy_segment_tree<long long, sum, long long, add, sum> st{1, 2, 3, 4, 5};
st.apply(1, 3, 10);         // {1, 12, 13, 14, 5}
long long total = st[0, 4]; // 45
st[0] = 7;                  // {7, 12, 13, 14, 5}
long long front = st[0, 1]; // 19
```

Range add, range min. Adding `u` raises a minimum by `u` whatever the length,
so `apply` takes two parameters. Two additions combine by adding, so the same
lambda serves as `compose`:

```cpp
auto mn = [](long long x, long long y) { return std::min(x, y); };
auto add = [](long long x, long long u) { return x + u; };
lazy_segment_tree<long long, mn, long long, add, add> st{5, 3, 8, 6};
st.apply(1, 2, 4);        // {5, 7, 12, 6}
long long low = st[0, 3]; // 5
```

Range affine map `x -> b * x + c` with range sum modulo 998244353, where the
order of updates matters:

```cpp
using affine = std::pair<mint, mint>; // {b, c}
auto sum = [](mint x, mint y) { return x + y; };
auto act = [](mint x, const affine& u, std::size_t len) {
    return u.first * x + u.second * len;
};
auto compose = [](const affine& u, const affine& v) {
    return affine{u.first * v.first, u.second * v.first + v.second};
};
lazy_segment_tree<mint, sum, affine, act, compose> st{1, 2, 3};
st.apply(0, 2, {2, 1}); // {3, 5, 7}
st.apply(1, 2, {3, 0}); // {3, 15, 21}
mint total = st[0, 2];  // 39
```

**Notes**

- The two-argument form is as fast as spelling out assignment with five
  arguments: both took about 150 to 170 ms for 10^6 operations on 10^6 elements.
- For range add with range sum alone, `range_fenwick_tree` is simpler and
  faster: about 36 ms against 280 ms for the same workload.
- Reads push pending updates down, so `st[l, r]` and `st[i]` change internal
  storage even on a `const` tree.
- Memory is `2 * bit_ceil(n)` values plus `bit_ceil(n)` pending updates.
- `st[l, r]` returns a `T` directly. Only `st[i]` returns a proxy.

## modint.hpp

Integers modulo `M`. `mint` is `modint<998244353>`.

**Create**

```cpp
mint a = 5;                     // From any integer type.
mint b = -1;                    // Negative values are reduced: 998244352.
modint<1'000'000'007> c = 123;  // Another fixed modulus.
mint d = mint::raw(7);          // Skips reduction; the value must be below M.
```

**Operations**

| Expression | Result | Time |
|---|---|---|
| `+`, `-`, `*`, `+=`, `-=`, `*=` | Arithmetic modulo `M` | O(1) |
| `/`, `/=` | Multiplies by the inverse; throws `std::domain_error` if there is none | O(log M) |
| `++`, `--`, unary `-`, `==`, `!=` | As for integers | O(1) |
| `x.pow(e)` | `x` to the power `e`; a negative `e` uses the inverse | O(log e) |
| `x.inv()` | Inverse of `x`; throws `std::domain_error` if there is none | O(log M) |
| `x.val()` | Value in `[0, M)` as `std::uint32_t` | O(1) |
| `static_cast<long long>(x)` | Value as another integer type | O(1) |
| `mint::mod()` | `M` | O(1) |
| `std::cin >> x`, `std::cout << x` | Input of any length, and output | |
| `std::unordered_map<mint, V>`, `std::unordered_set<mint>` | Hash tables keyed by `mint` | O(1) average |
| `x.hash()` | Hash of `x`, equal for equal values within one run | O(1) |

Integers mix freely with `mint`: `a + 3`, `2 * a` and `a == 0` all work.

**Avoiding overflow**

`mint` reduces every result, but only after a value has been converted to
`mint`. Arithmetic on plain integers before that point can still overflow:

```cpp
long long n = 10'000'000'000;
mint wrong = n * n;                // 64458599: n * n overflows long long first.
mint right = mint(n) * n;          // 731740737
mint half = mint(n) * (n + 1) / 2; // n(n + 1) / 2 modulo M.
```

- Convert the first operand, as in `mint(n) * n`. The rest of the expression
  then runs in `mint`.
- Keep arithmetic in `mint` and call `val()` at the end. `a.val() * b.val()`
  multiplies two `std::uint32_t` values, which wraps around without any error
  or sanitizer warning. Write `(a * b).val()` instead.
- Read large inputs straight into `mint`. `std::cin >> x` accepts integers of
  any length, such as 10^30 or a 10^5-digit number, and reduces them while
  reading. Reading into `long long` first fails above about 9.2 * 10^18.

**Example**

```cpp
mint a = 2;
mint b = a.pow(10);  // 1024
mint c = b / a;      // 512
mint d = a.pow(-1);  // 499122177, the inverse of 2.
auto value = c.val();
```

Binomial coefficients from factorials:

```cpp
std::vector<mint> fact(n + 1, 1);
for (int i = 1; i <= n; ++i) fact[i] = fact[i - 1] * i;
auto choose = [&](int m, int k) { return fact[m] / (fact[k] * fact[m - k]); };
```

**Runtime modulus**

```cpp
using rmint = modint<0>;
rmint::set_mod(m); // 1 <= m <= 2^31; call before creating values.
rmint x = 10;
```

All `modint<0>` values share one modulus.

**Notes**

- `M` must be at most 2^31. It does not have to be prime, but `/`, `inv()` and
  negative powers need a value coprime to `M`. Otherwise they throw
  `std::domain_error`, and so does dividing by zero. In a constant expression
  the same mistake is a compile error.
- `mint::raw(x)` with `x >= M` throws `std::out_of_range`. `set_mod(m)` with `m`
  outside `[1, 2^31]` throws `std::invalid_argument`. Using `modint<0>` before
  `set_mod` is caught only by `assert`.
- `std::cin >> x` expects an optional sign followed by digits. Any other word
  sets the stream's fail state and leaves `x` unchanged.
- `mint` works as a key in `std::unordered_map`, `std::unordered_set` and
  `disjoint_set_union`. The hash mixes the value with a seed taken from the
  clock (SplitMix64), so inputs built to make hash tables slow cannot target
  it. The hash of a value changes from run to run.

## convolution.hpp

Multiplies polynomials: `c[k]` is the sum of `a[i] * b[j]` over `i + j = k`.
The result has `a.size() + b.size() - 1` elements, or none if either input is
empty. Both versions run in O((n + m) log(n + m)).

```cpp
std::vector<int> a{1, 2}, b{3, 4};
auto result = convolution(a, b);             // {3, 10, 8}
auto modular = convolution<998244353>(a, b); // {3, 10, 8}, computed modulo 998244353.
```

A common use is counting pair sums. If `count_a[v]` and `count_b[v]` count how
often `v` appears in two lists, then `convolution(count_a, count_b)[s]` is the
number of pairs that add up to `s`.

**FFT version: `convolution(a, b)`**

- Takes `std::vector<T>` for any integer or floating-point `T` (not `bool`) and
  returns `std::vector<T>`. Integer results are rounded.
- If an integer result does not fit in `T`, it throws `std::overflow_error`.
  Convert the inputs to `long long` when results can exceed `int`.
- On Apple Silicon `long double` has the same precision as `double`. Integer
  results are exact while every result coefficient stays below about 10^14
  (tested exact up to 3 * 10^14, wrong from 10^15). Above that, use the NTT
  version.

**NTT version: `convolution<MOD>(a, b)`**

- Takes integer inputs, reduces them modulo `MOD` (negatives are fine) and
  returns values in `[0, MOD)`. The element type is `T` if `T` can hold
  `MOD - 1`, otherwise `std::uint32_t`.
- `MOD` must be prime, which is checked at compile time.
- `MOD - 1` must be divisible by the result length rounded up to a power of
  two; otherwise it throws `std::length_error`. With 998244353 = 119 * 2^23 + 1,
  results can have up to 2^23 = 8,388,608 elements. Other suitable primes are
  167772161 (2^25), 469762049 (2^26) and 754974721 (2^24).
- For `std::vector<mint>`, convert to integers first:

```cpp
auto values = [](const std::vector<mint>& v) {
    return v | std::views::transform(&mint::val) | std::ranges::to<std::vector>();
};
std::vector<mint> c(std::from_range, convolution<998244353>(values(p), values(q)));
```

## io.hpp

`std::cin >>` and `std::cout <<` for ranges, pairs, tuples and `__int128`.
Ranges include vectors, arrays, C arrays, deques, lists, sets, maps, spans and
views, nested to any depth. Each element is read and printed with its own `>>`
and `<<`, so containers of `mint` or of your own types work too.

**Reading**

A container is read at its current size, so size it first:

```cpp
int n, m;
std::cin >> n >> m;
std::vector<long long> a(n);
std::vector<std::pair<int, int>> edges(m); // m lines of "u v".
std::vector<std::string> grid(n);          // n rows of a character grid.
std::vector<std::vector<int>> table(n, std::vector<int>(m));
std::cin >> a >> edges >> grid >> table;
```

A view reads into part of a container, or into several containers at once:

```cpp
std::vector<int> b(n + 1), x(n), y(n);
std::cin >> std::span(b).subspan(1); // 1-indexed: fills b[1] to b[n].
std::cin >> std::views::zip(x, y);   // n lines of "x_i y_i".
```

**Printing**

| Value | Printed as |
|---|---|
| `std::vector{1, 2, 3}`, `std::set{3, 1, 2}`, `std::views::iota(1, 4)` | `1 2 3` |
| `std::pair{1, 2.5}`, `std::tuple{1, 'x', 2.5}` | `1 2.5`, `1 x 2.5` |
| `std::vector<std::vector<int>>{{1, 2}, {3, 4}}` | `1 2\n3 4` |
| `std::vector<std::pair<int, int>>{{1, 2}, {3, 4}}` | `1 2\n3 4` |
| `std::map<int, int>{{1, 2}, {3, 4}}` | `1 2\n3 4` |
| `std::vector<std::string>{"#.", ".#"}` | `#.\n.#` |
| `std::vector<char>{'#', '.'}` | `#.` |
| An empty range | Nothing |

`\n` marks a line break. Elements are separated by a space, except that
characters are printed back to back and elements that are themselves ranges,
strings, pairs or tuples go on separate lines. Nothing is printed after the
last element, so end the line yourself: `std::cout << a << '\n';`.

**Example**

Reading a tree and printing its adjacency lists:

```cpp
int n;
std::cin >> n;
std::vector<std::pair<int, int>> edges(n - 1);
std::cin >> edges;
std::vector<std::vector<int>> adj(n);
for (auto [u, v] : edges) {
    adj[u - 1].push_back(v);
    adj[v - 1].push_back(u);
}
std::cout << adj << '\n'; // Line k lists the vertices adjacent to vertex k.
```

Exact products of two `long long` values:

```cpp
long long a, b;
std::cin >> a >> b;
std::cout << static_cast<__int128>(a) * b << '\n'; // Exact even above 9.2 * 10^18.
```

**Notes**

- Built-in types, `std::string`, C strings, `std::bitset` and `std::complex`
  keep their standard `>>` and `<<`. A type with its own operators keeps them
  too, even if it is a range.
- Sets and maps can be printed but not read, because their keys are `const`.
  Read into a `std::vector` and build them from it.
- Numbers follow the stream's format, so
  `std::cout << std::fixed << std::setprecision(9) << v` prints every element of
  `v` with 9 decimals.
- `std::vector<bool>` reads `0` and `1`.
- `__int128` and `unsigned __int128` are exact over their whole range. Reading
  takes the next word and uses its digits, negated if the word starts with `-`,
  so malformed input is not detected: `12a3` reads as 123.
- Printing a view needs one that can be iterated while `const`. Views such as
  `std::views::filter` cannot, so copy them into a container first with
  `std::ranges::to<std::vector>()`.
- Ranges cost about the same as a hand-written loop: printing 2 * 10^6
  `long long` values took about 60 ms and reading them about 85 ms, through
  string streams.
- `__int128` is printed one digit at a time. 10^6 values take about 180 ms at
  18 digits and 550 ms at 39 digits, so print as `long long` when the values
  fit. Reading 10^6 values takes about 140 ms.
- When pasting this header into a solution, put any `#define int long long`
  after it. Standard headers included after that define fail to compile.
