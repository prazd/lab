#include <iostream>
#include <charconv>
#include <cmath>
#include <cassert>
#include <vector>

struct FancyMicrowave {
    enum Command {Concat, Mul, Div, Replace, Oct, Bksp};
    size_t n = 0;
    constexpr size_t dec_count(size_t v){
        size_t res = 0;
        while(v){v/=10;++res;}
        return res;
    }
    constexpr void exec(std::string_view sv){
        auto cmd = parse(sv);
        switch(cmd){
            case Concat: {
                size_t v = 0;
                std::from_chars(sv.data() + 1, sv.data() + sv.size()-1, v);
                n *= std::pow(10, dec_count(v));
                n += v;
                break;
            }
            case Div: {
                size_t v = 0;
                std::from_chars(sv.data() + 2, sv.data() + sv.size()-1, v);
                n/=v;
                break;
            }
            case Mul: {
                size_t v = 0;
                std::from_chars(sv.data() + 2, sv.data() + sv.size()-1, v);
                n*=v;
                break;
            }
            case Bksp: {
                n/=10;
                break;
            }
            case Oct: {
                size_t res = 0;
                size_t d = 1;
                while(n){
                   res += ((n & 0x7) * d);
                   d*=10;
                   n >>= 3;
                }
                n = res;
                break;
            }
            case Replace: {
                size_t a = 0, b = 0;
                auto it = std::find(sv.begin(), sv.end(), '>');
                std::from_chars(sv.data() + 1, sv.data() + (it - sv.begin()) - 1, a);
                std::from_chars(sv.data() + ((it + 1) - sv.begin()), sv.data() + sv.size()-1, b);
                size_t ac = std::pow(10, dec_count(a));
                size_t bc = std::pow(10, dec_count(b));
                size_t res = 0;
                size_t c = 0;
                size_t d = 0;
                while(n){
                    d = dec_count(res);
                    c = n % ac;
                    res += (c == a ? b : c) * std::pow(10, d);
                    n/=ac;
                }
                n = res;
                break;
            }
        }
    }

    static inline auto generate_indexes_cmds(size_t n, size_t cmd_sz){
        std::vector<std::vector<size_t>> res;
        auto sz = std::pow(cmd_sz, n);
        res.reserve(sz);
        for (size_t i = 0; i != sz; ++i){
            std::vector<size_t> tmp;
            auto k = i;
            for (size_t j = 0; j != n; ++j){
                tmp.push_back(k%cmd_sz);
                k/=cmd_sz;
            }
            res.push_back(tmp);
        }
        return res;
    }

    constexpr Command parse(std::string_view sv){
        if (sv[1] == '*') return Mul;
        if (sv[1] == '/') return Div;
        if (sv.substr(1,3) == std::string_view("oct")) return Oct;
        if (sv.substr(1,4) == std::string_view("bksp")) return Bksp;
        for (size_t i = 0, e = sv.size(); i != e; ++i){
            if (sv[i] == '-' && i + 1 != e && sv[i + 1] == '>') return Replace;
        }
        return Concat;
    }
};

consteval void tests(){
    static_assert(FancyMicrowave{}.parse("[*999]") == FancyMicrowave::Mul); 
    static_assert(FancyMicrowave{}.parse("[222->223]") == FancyMicrowave::Replace); 
    static_assert(FancyMicrowave{}.parse("[oct]") == FancyMicrowave::Oct);
    static_assert(FancyMicrowave{}.parse("[bksp]") == FancyMicrowave::Bksp);
    static_assert(FancyMicrowave{}.parse("[/222]") == FancyMicrowave::Div);
    static_assert(FancyMicrowave{}.parse("[223]") == FancyMicrowave::Concat);
    FancyMicrowave fm;
    
    fm.exec("[9]");
    assert(fm.n == 9);
    fm.exec("[/2]");
    assert(fm.n == 4);
    fm.exec("[5]");
    assert(fm.n == 45);
    fm.exec("[bksp]");
    assert(fm.n == 4);
    fm.exec("[bksp]");
    assert(fm.n == 0);
    fm.exec("[123]");
    assert(fm.n == 123);
    fm.exec("[oct]");
    assert(fm.n == 173);
    fm.exec("[oct]");
    assert(fm.n == 255);
    fm.exec("[5->111]");
    assert(fm.n == 2111111);
    fm.exec("[111->1]");
    assert(fm.n == 211);
}

// TODO: finish tests
int main(){
    tests();
    auto r1 = FancyMicrowave::generate_indexes_cmds(1, 6);
    auto r2 = FancyMicrowave::generate_indexes_cmds(2, 6);
    auto r3 = FancyMicrowave::generate_indexes_cmds(3, 6);
    std::vector<std::vector<size_t>> r{};
    r.reserve(r1.size() + r2.size() + r3.size());
    std::merge(r1.begin(), r1.end(), r2.begin(), r2.end(), std::back_inserter(r));
    std::copy(r3.begin(), r3.end(), std::back_inserter(r));
    for (const auto& v: r){
        for (auto el: v) std::cout << el << ' ';
        std::cout << '\n';
    }
}
