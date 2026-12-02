#include <iostream>
#include <fstream>
#include <vector>
#include <filesystem>
#include <cassert>
#include <algorithm>

auto read(const std::string& path){
    std::ifstream f(path);
    if (!f.is_open()) std::abort();
    std::string res;
    auto sz = std::filesystem::file_size(path); 
    res.resize(sz);
    f.read(res.data(), sz);
    return res;
}


struct Waipoint {
    static constexpr std::string_view p = "roygbv";
    size_t i = 0;
    size_t go_to(char s){
        size_t res = 1;
        i = (i + 1) % 6;
        while(s != p[i]){
            i = (i + 1) % 6;
            ++res;
        }

        return res;
    }
};

size_t count_path(const std::string& program){
    Waipoint w;
    size_t result = 0;
    for (auto c: program)
        result += w.go_to(c);
    return result;
}

void reorder(std::string& program){
    enum E {R=0x1,V=0x2,B=0x4,G=0x8,Y=0x10,O=0x20};
    unsigned char state = 0x3f;

    auto it = program.begin();
    auto ite = program.end();

    auto f = [&](char c, E e){
        auto r = std::find(it, ite, c);
        if (r == ite) {state ^= e; return false;}
        std::swap(*r, *it);
        return true;
    };

    while (it != ite){
        if ((state & R) && f('r', R)) {++it; continue;}
        if ((state & V) && f('v', V)) {++it; continue;}
        if ((state & B) && f('b', B)) {++it; continue;}
        if ((state & G) && f('g', G)) {++it; continue;}
        if ((state & Y) && f('y', Y)) {++it; continue;}
        if ((state & O) && f('o', O)) {++it; continue;}
    }
}

int main(){
    assert(count_path("obbvb") == 16);
    assert(count_path("roygbv") == 11);
    assert(count_path("vbgyor") == 30);
    assert(count_path("vvvvvv") == 35);

   auto v = read("/Users/prazd/Desktop/books/cpp/cpp/aoc/d2/input.txt"); 
   std::cout << "Res:" << count_path(v) << '\n';

   reorder(v);
   std::cout << v << '\n';
   std::cout << "Reorder res:" << count_path(v) << '\n';
}
