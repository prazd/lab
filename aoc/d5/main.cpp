#include <iostream>
#include <charconv>
#include <cmath>
#include <cassert>
#include <vector>
#include <set>
#include <algorithm>
#include <numeric>
#include <fstream>
#include <sstream>

#define LOGS 0

struct FancyMicrowave {
    enum Command {Concat, Mul, Div, Replace, Oct, Bksp};
    size_t n = 0;
    bool is_limit = false;
    size_t limit_dec = 0;
    static constexpr size_t dec_count(size_t v){
        size_t res = 0;
        do{v/=10;++res;} while (v);
        return res;
    }
    constexpr void exec(std::string_view sv){
        auto cmd = parse(sv);
        switch(cmd){
            case Concat: {
                size_t v = 0;
                std::from_chars(sv.data() + 1, sv.data() + sv.size()-1, v);
                auto res = n * std::pow(10, dec_count(v));
                res += v;
                if (is_limit && dec_count(res) > limit_dec) return;
                n = res;
                break;
            }
            case Div: {
                size_t v = 0;
                std::from_chars(sv.data() + 2, sv.data() + sv.size()-1, v);
                if (v) n/=v;
                break;
            }
            case Mul: {
                size_t v = 0;
                std::from_chars(sv.data() + 2, sv.data() + sv.size()-1, v);
                auto res = n * v;
                if (is_limit && dec_count(res) > limit_dec) return;
                n=res;
                break;
            }
            case Bksp: {
                n/=10;
                break;
            }
            case Oct: {
                size_t res = 0;
                size_t d = 1;
                auto v = n;
                while(v){
                   res += ((v & 0x7) * d);
                   d*=10;
                   v >>= 3;
                }
                if (is_limit && dec_count(res) > limit_dec) return;
                n = res;
                break;
            }
            case Replace: {
                size_t a = 0, b = 0;
                auto it = std::find(sv.begin(), sv.end(), '>');
                std::from_chars(sv.data() + 1, sv.data() + (it - sv.begin()) - 1, a);
                std::from_chars(sv.data() + ((it + 1) - sv.begin()), sv.data() + sv.size()-1, b);
                size_t ac = std::pow(10, dec_count(a));
                size_t res = 0;
                size_t c = 0;
                size_t d = 0;
                auto v = n;
                do {
                    d = res ? dec_count(res) : res;
                    c = v % ac;
                    res += ((c == a) ? b : c) * std::pow(10, d);
                    v/= ac;
                } while(v);
                if (is_limit && dec_count(res) > limit_dec) return;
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

    static inline void generate_indexes_cmds_lazy(auto& vcmd, size_t n, size_t cmd_sz){
        static size_t i = 0;
        auto sz = std::pow(cmd_sz, n);
        if (i != sz){
            auto k = i;
            for (size_t j = 0; j != n; ++j){
                vcmd.push_back(k%cmd_sz);
                k/=cmd_sz;
            }
            ++i;
            return;
        }
        i = 0;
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

void tests(){
    static_assert(FancyMicrowave::dec_count(2343) == 4);
    static_assert(FancyMicrowave::dec_count(123) == 3);
    static_assert(FancyMicrowave::dec_count(12) == 2);
    static_assert(FancyMicrowave::dec_count(1) == 1);
    static_assert(FancyMicrowave::dec_count(0) == 1);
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

auto generate_cmd_list(size_t n, size_t sz){
    std::vector<std::vector<std::vector<size_t>>> res;
    for (size_t i = 1; i<=n; ++i)
        res.push_back(FancyMicrowave::generate_indexes_cmds(i, sz));
    return res;
}

void get_cmd_list_lazy(auto& vcmd, size_t n, size_t sz){
    static ssize_t i = 1;
    if (i != n+1){
        FancyMicrowave::generate_indexes_cmds_lazy(vcmd, i, sz);
        if (vcmd.empty()) {
            ++i;
            std::cout << "I:" << i << '\n';
            if (i != n + 1)
                FancyMicrowave::generate_indexes_cmds_lazy(vcmd, i, sz);
        }
    }
}


auto exec_cmds(FancyMicrowave& fm, const auto& cmd_list, const auto& cmds){
    std::set<size_t> res{};
    for (const auto& cl: cmd_list){
        for (size_t ki = 0, e = cl.size(); ki != e; ++ki){
            fm.n = 0;
    #if LOGS
            std::cout << "Ki:" << ki << ' ';
    #endif
            for (auto i: cl[ki]){
                fm.exec(cmds[i]);
    #if LOGS
                std::cout << cmds[i] << ' ';
    #endif
            }
    #if LOGS
            std::cout << " n:" << fm.n << '\n';
    #endif
            res.insert(fm.n);
        }
        }  
    #if LOGS
        for (auto el: res) std::cout << el << '\n';
    #endif

    return res;
}

auto exec_cmds_lazy(FancyMicrowave& fm, const auto& cmds, size_t cmd_sz, auto& ss){
    std::set<size_t> res{};
    std::vector<size_t> vcmd;
    vcmd.reserve(cmd_sz);
    while(1){
        vcmd.clear();
        get_cmd_list_lazy(vcmd, cmd_sz, cmds.size());
        if (vcmd.empty()) break;
        fm.n = 0;
        for (auto i: vcmd) {
            fm.exec(cmds[i]);
        }
        if (!res.contains(fm.n)){
            for (auto i: vcmd)
                ss << cmds[i] << ' ';
            ss << " res:" << fm.n << '\n';
        }
        res.insert(fm.n);
    }
    return res;
}

void save_res(auto& ss){
    std::ofstream f("res.txt");
    if (!f.is_open()) std::abort();
    f << ss.rdbuf();
}

int main(){
    tests();
#if 1
    std::vector<std::string_view> cmds = {"[9]", "[*9]", "[/2]", "[1->9]", "[oct]", "[bksp]"};
#else
    std::vector<std::string_view> cmds = {"[9]", "[bksp]", "[*9]", "[/2]", "[*5]", "[oct]", "[1->9]", "[0->2]", "[3]"};
#endif    
    FancyMicrowave fm;
    auto sz = cmds.size();

    auto cmd_list = generate_cmd_list(3, sz);
    std::cout << "SZ:" << cmd_list.size() << '\n';

    auto res = exec_cmds(fm, cmd_list, cmds);
    std::cout << "Res(1-3):"<< "sz:" << res.size() << " sum:" << std::accumulate(res.begin(), res.end(), 0) << '\n';
// TODO: debug
    std::stringstream ss;
    fm.is_limit = true;
    fm.limit_dec = 4;
    auto resl_all = exec_cmds_lazy(fm,  cmds,  cmds.size(), ss);
    std::cout << "Resl_all:"<< "sz:" << resl_all.size() << " sum:" << std::accumulate(resl_all.begin(), resl_all.end(), 0) << '\n';
    save_res(ss);
}
