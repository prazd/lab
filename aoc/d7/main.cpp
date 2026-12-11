#include <iostream>
#include <unordered_map>
#include <unordered_set>
#include <charconv>
#include <cmath>
#include <cassert>
#include <vector>
#include <set>
#include <algorithm>
#include <numeric>
#include <fstream>
#include <sstream>

auto read(const std::string& path){
    std::ifstream f(path);
    if (!f.is_open()) std::abort();
    std::vector<std::string> res;
    std::string s;
    while(std::getline(f, s))
        res.emplace_back(std::move(s));
    return res;
}


struct Finder {
    enum Command {At, From, Between, Unknown};
    static constexpr inline std::string_view cmd_sv[] = {"at","from","between", "unknown"};
    std::unordered_map<std::string_view, std::pair<ssize_t, ssize_t>> map;
    std::unordered_set<std::string_view> tasks;
    bool last_exec = false;
    Command parse(std::string_view sv){
        for (size_t i = 0, e = std::size(cmd_sv); i != e; ++i){
            if (sv.contains(cmd_sv[i])) return (Command)i;
        } 
        return Unknown;
    }

    void add(std::string_view sv){
        tasks.insert(sv);
    }

    auto next_space(auto it){
        size_t i = 0;
        while(*it != ' ') {++it; ++i;}
        return i;
    }

    ssize_t find_sub(std::string_view sv, std::string_view sub){
        for (size_t i = 0, e = sv.size(); i != e; ++i){
            if (sv[i] == sub[0]){
                bool ok = true;
                for (size_t j = i, k = 0, e = sub.size(); k != e; ++k, ++j){
                    if (sv[j] != sub[k]) {ok = false; break;}
                }
                if (ok) return i;
            }
        }
        return -1;
    }

    void exec(std::string_view sv){
        last_exec = false;
        switch(parse(sv)){
            case At:{
                auto key = sv.substr(0, next_space(sv.begin()));
                size_t n_index = find_sub(sv, "at") + 3;
                size_t a = 0, b = 0;
                auto n_sub = sv.substr(n_index);
                auto ite = std::find(n_sub.begin(), n_sub.end(), ',');
                std::from_chars(n_sub.begin(), ite, a);
                std::from_chars(ite+1, sv.end(), b);
                map[key] = {a,b};
                last_exec = true;
                break;       
           }
           case From: {
               auto key = sv.substr(0, next_space(sv.begin()));
               size_t from_index = find_sub(sv, "from") + 5;
               auto from_key = sv.substr(from_index);
               if (!map.contains(from_key)) {break;}
               size_t n_index = find_sub(sv, "is") + 2;
               ssize_t a = 0, b = 0;
               auto n_sub = sv.substr(n_index+1);
               bool plus_a = (*n_sub.begin()) == '+';
               auto ite = std::find(n_sub.begin(), n_sub.end(), ',');
               std::from_chars(n_sub.begin()+1, ite, a);
               a *= (plus_a ? 1 : -1);
               bool plus_b = (*(ite+1) == '+');
               std::from_chars(ite+2, n_sub.end(), b);
               b *= (plus_b ? 1 : -1);
               auto [ca, cb] = map[from_key];
               map[key] = {ca + a, cb + b};
               last_exec = true; 
               break;
           }
           case Between: {
            auto key = sv.substr(0, next_space(sv.begin()));
            size_t between_index = find_sub(sv, "between") + 8;
            auto f_key = sv.substr(between_index, next_space(sv.begin() + between_index));
            if (!map.contains(f_key)) { break;}
            size_t and_index = find_sub(sv, "and") + 4;
            auto s_key = sv.substr(and_index);
            if (!map.contains(s_key)) {break;}
            auto [fa,fb] = map[f_key];
            auto [sa,sb] = map[s_key];
            auto k_fa = (fa > sa) ? ((fa-sa)/2) : (sa-fa)/2;
            auto k_sa = (fb > sb) ? ((fb-sb)/2) : (sb-fb)/2;
            auto f = (fa < sa) ? (fa + k_fa) : (sa + k_fa);
            auto s = (fb < sb) ? (fb + k_sa) : (sb + k_sa);
            map[key] = {f, s};
            last_exec = true;
            break;
           }
        }
    }

    auto find_point(std::string_view key){
        if (map.contains(key)){
            return map[key];
        }
        while(!tasks.empty()){
            std::vector<std::string_view> d_task;
            for (auto el: tasks){
                exec(el);
                if (last_exec) d_task.push_back(el);
            }
            for (auto el: d_task)
                tasks.erase(el);
            if (map.contains(key)) break;
        }
        return map[key];
    }
    void print(){
        for (auto [key, value]: map){
            std::cout << "key:" << key << " a:" << value.first << " b:" << value.second << '\n';
        }
    }
};

void tests(){
    Finder f;
    f.add("A is at 10606,13707");
    f.add("B is +17,-161 from A");
    f.add("C is -91,+60 from D");
    f.add("E is at 10379,13888");
    f.add("G is +0,-0 from H");
    f.add("SHOVEL is between F and C");
    f.add("F is at 9960,13817");
    f.add("D is between E and B");
    auto [a, b] = f.find_point("SHOVEL");
    assert(a == 10185 && b == 13797);
}


int main(){
    tests();
    Finder f;
    auto v = read("/Users/prazd/Desktop/books/cpp/cpp/aoc/d7/input.txt");
    for (const auto& el: v) f.add(std::string_view(el));
    auto [a, b] = f.find_point("SHOVEL");
    std::cout << "A:" << a << " B:" << b << '\n';
}
