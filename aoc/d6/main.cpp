#include <charconv>
#include <cassert>
#include <vector>
#include <set>
#include <numeric>
#include <fstream>
#include <sstream>
#include <map>
#include <iostream>
#include <unordered_set>
#include <array>

auto read(const std::string& path){
    std::ifstream f(path);
    if (!f.is_open()) std::abort();
    std::vector<std::string> res;
    std::string s;
    while(std::getline(f, s))
        res.emplace_back(std::move(s));
    return res;
}


size_t calc_size(auto& res, const auto key){
    size_t len = 1;
    size_t k1 = key;
    size_t prev = key;
    while(res[k1].size() == 3){
        bool found = false;
        for (auto el: res[k1]){
            if (res[el].size() == 3 && el != prev){
                prev = std::exchange(k1, el);
                found = true;
                ++len;
                break;
            }
        }
        if (!found) break;
    }
    return len;
}

size_t side_mid(auto& res, const auto t, size_t m){
    auto [k, sz1, sz2] = t;
    auto l1 = sz1/2;
    auto l2 = sz2/2;
    std::unordered_set<size_t> prev0;
    auto f = res[k][m];
    for (size_t i = 0; i <= l1; ++i){
        for (auto el: res[f]){
            if (res[el].size() == 3 && !prev0.contains(el)){
                prev0.insert(f);
                f = el;
                break;
            }
        }
    }

    size_t a[2]{};
    size_t i = 0;
    for (auto el: res[f]){
        if (res[el].size() == 3) {
            a[i++] = el;
        } else {
            prev0.insert(f);
            f = el;
        }
    }

    size_t next[2]{};
    size_t j = 0;
    size_t key_next = 0;
    for (i = 0; i <= (l2); ++i){
        for (auto el: res[f]){
            if (prev0.contains(el)) continue;
            bool found = false;
            for (auto e: res[el]){
                if (e == a[0] || e == a[1]){
                    found = true;
                    break;
                }
            }
            if (found){
                next[j++] = el;
            } else {
                key_next = el;
            }
        }
        prev0.insert(f);
        prev0.insert(next[0]);
        prev0.insert(next[1]);
        a[0] = next[0];
        a[1] = next[1];
        j = 0;
        f = key_next;
    }
    return f;
}


void find_mid(const auto& s){
    std::map<size_t, std::vector<size_t>> res;
    std::vector<size_t> edges;
    for (const auto& el: s){
        auto begin = el.begin();
        size_t i = 0;
        while(*(begin + i) != '-') ++i;
        size_t key{};
        std::from_chars(el.data(), el.data() + i, key);
        edges.clear();
        ++i;
        auto pit = i;
        while((begin + i) != el.end()){
            size_t e{};
            while((*(begin + i)) != ',' && (begin + i) != el.end()) ++i;
            std::from_chars(el.data() + pit, el.data() + i, e);
            res[key].push_back(e);
            res[e].push_back(key);
            if((begin + i) != el.end()) ++i;
            pit = i;
        }
    }

    // x      x
    // x      x
    std::array<std::tuple<size_t, size_t, size_t>, 4> angles{};
    size_t i = 0;
    for (const auto& [key, v]: res){
        if (v.size() == 2){
            auto s1 = calc_size(res, v[0]);
            auto s2 = calc_size(res, v[1]);
            angles[i++] = {key,s1,s2};
        }
    }

    // TODO: debug
    for (size_t i = 0; i != 4; ++i){
        auto [k,s1,s2] = angles[i];
        std::cout << "key:" << k << " sz1:" << s1 << " sz2:" << s2 << " - " <<
        side_mid(res, angles[i], 0) << ' ' <<  side_mid(res, angles[i], 1) << '\n';
    }
}

int main(){
     auto v = read("/Users/prazd/Desktop/books/cpp/cpp/aoc/d6/input.txt");
    find_mid(v);
}