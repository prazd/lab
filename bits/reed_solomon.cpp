
#include <iostream>
#include <array>
#include <climits>
#include <bitset>

consteval size_t popcnt(std::integral auto n){
    size_t res = 0;
    while(n){n &= n - 1; ++res;}
    return res;
}

consteval size_t msb(std::integral auto n){
    size_t res = 0;
    auto sz = (sizeof(n) * CHAR_BIT);
    for (size_t i = 0; i != sz; ++i){
        res = (n & 1) ? i : res;
        n >>= 1;
    }
    return res;
}

template<size_t n>
consteval auto posarr(){
    constexpr size_t sz = popcnt(n);
    std::array<size_t, sz> res;
    size_t p = 0;
    for (size_t i = 0, e = sizeof(n) * CHAR_BIT; i != e; ++i){
        if (n & (1ul << i)) res[p++] = i;
    }
    return res;
}

constexpr size_t P = 0b10001'1101;
constexpr auto P_ARR = posarr<P>();

template<size_t a, size_t b, size_t sz>
consteval auto m1(){
    constexpr auto pb = posarr<b>();
    std::array<size_t, pb.size()> arr;
    size_t p = 0;
    for (size_t i = 0, e = sizeof(a) * CHAR_BIT; i != e; ++i){
        if (auto k = 1ul << i; a & k) {
            size_t n = 0;
            for (auto el: pb){
                n |= (k << el);
            }
            arr[p++] = n;
        }
    }
    return arr;
}

template<size_t a, size_t b, size_t sz>
consteval auto mul(){
    constexpr auto arr = m1<a,b,sz>();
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

// TODO: finish
int main(){
    static_assert(posarr<10>() == std::array<size_t,2>{1,3});
    static_assert(posarr<15>() == std::array<size_t,4>{0,1,2,3});
    static_assert(posarr<15>() == std::array<size_t,4>{0,1,2,3});
    static_assert(mul<83,202,8>() == 143);
}