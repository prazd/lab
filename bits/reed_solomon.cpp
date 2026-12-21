
#include <iostream>
#include <array>
#include <climits>
#include <bitset>
#include <vector>
#include <optional>
#include <cassert>

constexpr size_t popcnt(std::integral auto n){
    size_t res = 0;
    while(n){n &= n - 1; ++res;}
    return res;
}

constexpr size_t msb(std::integral auto n){
    size_t res = 0;
    auto sz = (sizeof(n) * CHAR_BIT);
    for (size_t i = 0; i != sz; ++i){
        res = (n & 1) ? i : res;
        n >>= 1;
    }
    return res;
}

auto posarr(size_t n){
    size_t sz = popcnt(n);
    std::vector<size_t> res;
    res.resize(sz);
    size_t p = 0;
    for (size_t i = 0, e = sizeof(n) * CHAR_BIT; i != e; ++i){
        if (n & (1ul << i)) res[p++] = i;
    }
    return res;
}

constexpr size_t P = 0b10001'1101;
constexpr size_t A = 2;
constexpr size_t B = 0;
constexpr size_t P_MSB = msb(P);
const auto P_ARR = posarr(P);

auto m1(size_t a, size_t b, size_t sz){
    auto pb = posarr(b);
    std::vector<size_t> arr;
    for (size_t i = 0, e = sizeof(a) * CHAR_BIT; i != e; ++i){
        if (auto k = 1ul << i; a & k) {
            size_t n = 0;
            for (auto el: pb){
                n |= (k << el);
            }
            arr.push_back(n);
        }
    }
    return arr;
}

auto mul(size_t a, size_t b, size_t sz){
    auto arr = m1(a,b,sz);
    size_t res = 0;
    for (auto el: arr) res ^= el;
    size_t x = msb(arr[arr.size()-1]);
    while(x >= sz){
        ssize_t z = x - sz;
        auto n = P;
        n <<= z;
        res ^= n;
        size_t msb_res = 0;
        size_t rc = res;
        for (size_t i = 0, e = (sizeof(res) * CHAR_BIT); i != e; ++i){
            msb_res = (rc & 1) ? i : msb_res;
            rc >>= 1;
        }
        x = msb_res;
    }
    return res;
}

struct N {
    size_t power = 1;
    size_t n = 1;
    enum S{X,A} s = X;
    N(size_t power, size_t n): power(power), n(n), s(X){}
    N(size_t n): n(n), s(A){}
    std::optional<N> operator*(const N& rhs){
        if (s == X && rhs.s == X){
            return N{power + rhs.power, mul(n, rhs.n, P_MSB)};
        } else if (s == A && rhs.s == X){
            return N{rhs.power, mul(n, rhs.n, P_MSB)};
        } else if (s == A && rhs.s == A){
            return N{mul(n, rhs.n, P_MSB)};
        } else if (s == X && rhs.s == A){
            return N{power, mul(n, rhs.n, P_MSB)};
        }
        return std::nullopt;
    }
    bool operator==(const N& x)const{
        return power == x.power && n == x.n;
    }
};

auto mul(auto& n1v, auto& n2v){
    std::vector<N> res;
    for (auto el1: n1v){
        for (auto el2: n2v){
            auto r = el1 * el2;
            if (r.has_value()) res.push_back(r.value());
        }
    }
    // TODO: reduce
    return res;
}

// TODO: finish
int main(){
    auto c1 = posarr(15);
    auto e1 = std::vector<size_t>{0,1,2,3};
    assert(std::equal(c1.begin(),c1.end(), e1.begin(), e1.end()));

    auto c2 = posarr(10);
    auto e2 = std::vector<size_t>{1,3};
    assert(std::equal(c2.begin(),c2.end(), e2.begin(), e2.end()));
    assert(mul(83,202,8) == 143);

    assert((N{0,1} * 2 == N{0,2}));
    assert((N{1,1} * N{2,3} == N{3,3}));


    std::vector<N> n1v{N{1,1}, N{1}};
    std::vector<N> n2v{N{1,1}, N{2}};
    auto res = mul(n1v,n2v);
    std::vector<N> en1{N{2,1}, N{1,2}, N{1,1}, N{2}};
    assert(std::equal(res.begin(), res.end(), en1.begin(),en1.end()));

    std::vector<N> n3v{N{1,1}, N{4}};
    std::vector<N> en2{N{3,1}, N{2,4}, N{2,2}, N{1,8},
                       N{2,1}, N{1,4}, {1,2}, {8}};
    auto res2 = mul(res,n3v);
    assert(std::equal(res2.begin(), res2.end(), en2.begin(),en2.end()));
}