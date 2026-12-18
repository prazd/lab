#include <tuple>
consteval auto cswap(bool a, bool b, bool c){
    return c ? std::tuple(b,a,c) : std::tuple(a,b,c);
}

consteval auto cnot(bool a){
    auto [a1,b1,c1] = cswap(1,0,a);
    return a1;
}

consteval auto cand(bool a, bool b){
    auto [a1,b1,c1] = cswap(0,a,b);
    return a1;
}

consteval auto cand1(bool a, bool b){
    auto [a1,b1,c1] = cswap(0,1,a);
    auto [a2,b2,c2] = cswap(0,a1,b);
    return a2;
}

consteval auto nand(bool a, bool b){
    return cnot(cand(a,b));
}

consteval auto cor(bool a, bool b) {
    auto [a1,b1,c1] = cswap(a,b,b);
    return a1;
}

consteval auto cor1(bool a, bool b) {
    return cnot(cand(cnot(a),cnot(b)));
}

consteval auto cxor(bool a, bool b) {
    auto [a1,b1,c1] = cswap(a,0,b);
    auto [a2,b2,c2] = cswap(b,a1,a);
    return a2;
}

consteval auto cxor1(bool a, bool b) {
    auto [a1,b1,c1] = cswap(a,0,b);
    auto [a2,b2,c2] = cswap(b,0,a);
    return cor(a1,a2);
}

consteval auto cxor2(bool a, bool b) {
    return cnot(cor(cand(a,b), cand(cnot(a), cnot(b))));
}

int main(){
    static_assert((cswap(0,1,1) == std::tuple{1,0,1}) & (cswap(0,1,0) == std::tuple{0,1,0}));
    static_assert(cnot(0) & !cnot(1));
    static_assert(cand(1,1) & !cand(1,0) & !cand(0,1) & !cand(0,0));
    static_assert(cand1(1,1) & !cand1(1,0) & !cand1(0,1) & !cand1(0,0));
    static_assert(!nand(1,1) & nand(1,0) & nand(0,1) & nand(0,0));
    static_assert(cor(1,1) & cor(1,0) & cor(0,1) & !cor(0,0));
    static_assert(cor1(1,1) & cor1(1,0) & cor1(0,1) & !cor1(0,0));
    static_assert(!cxor(1,1) & cxor(1,0) & cxor(0,1) & !cxor(0,0));
    static_assert(!cxor1(1,1) & cxor1(1,0) & cxor1(0,1) & !cxor1(0,0));
    static_assert(!cxor2(1,1) & cxor2(1,0) & cxor2(0,1) & !cxor2(0,0));
}