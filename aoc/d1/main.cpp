#include <iostream>
#include <fstream>
#include <vector>
#include <sstream>
#include <tuple>
#include <unordered_map>

auto read(const std::string& path){
    std::vector<int> res;
    std::ifstream f(path, std::ios::binary);
    if(!f.is_open()) std::abort();
    std::string l;
    while(std::getline(f, l))
        res.push_back(std::atoi(l.data()));
    return res;
}

auto top3(const std::vector<int>& vec){
    std::unordered_map<int,int> m;
    for (auto el: vec) ++m[el];

    int av = 0,bv = 0,cv = 0;
    int ak = 0,bk = 0,ck = 0;

    for (auto [k,v]: m){
        if (av > v) continue;
        else if (bv >= v) {av = v; ak = k; continue;}
        else if (cv >= v) {av = bv; ak = bk; bv = v; bk = k; continue;}
        else {av = bv; ak = bk; bv = cv; bk = ck; cv = v; ck = k; continue;}
    }
    return std::tuple(ak,bk,ck);
}

auto least3(const std::vector<int>& vec){
    std::unordered_map<int,int> m;
    for (auto el: vec) ++m[el];

    // or std::numeric_limits<int>::max()
    int av = 999,bv = 999,cv = 999;
    int ak = 999,bk = 999,ck = 999;

    for (auto [k,v]: m){
        if (av < v) continue;
        else if (bv <= v) {av = v; ak = k; continue;}
        else if (cv <= v) {av = bv; ak = bk; bv = v; bk = k; continue;}
        else {av = bv; ak = bk; bv = cv; bk = ck; cv = v; ck = k; continue;}
    }
    return std::tuple(ak,bk,ck);
}

int main(){
    auto v = read("/Users/prazd/Desktop/books/cpp/cpp/aoc/d1/input.txt");
    auto[a,b,c] = top3(v);
    std::cout << "A:" << a << " B:" << b << " C:" << c << '\n';
    std::cout << "Res:" << (a * b * c) << '\n';    // 687028804
    
    auto[a1,b1,c1] = least3(v);
    std::cout << "A:" << a1 << " B:" << b1 << " C:" << c1 << '\n';
    std::cout << "Res:" << (a1 * b1 * c1) << '\n'; // 312967830
}
