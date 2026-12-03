#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cassert>
#include <algorithm>
#include <array>
#include <utility>

auto read(const std::string& path){
    std::ifstream f(path);
    if (!f.is_open()) std::abort();
    std::vector<std::string> res;
    std::string s;
    while(std::getline(f, s))
        res.emplace_back(std::move(s));
    return res;
}

consteval size_t slen(std::string_view path){
    return std::count(path.begin(), path.end(), '\n') + 1;
}

template <size_t sz>
consteval auto read(std::string_view path){
    std::array<std::string_view, sz> res{};
    size_t b = 0;
    size_t res_i = 0;
    for (size_t i = 0, e = path.size(); i != e; ++i){
        if (path[i] == '\n' || i + 1 == e){
            res[res_i++] = std::string_view(path.begin() + b, (path.begin() + ((i + 1 == e) ? i + 1 : i)));
            b = i + 1;
        }
    }
    return res;
}


void print(const auto& vec, const auto& coord){
    for (auto [i,j]: coord) std::cout  << "{" << "i:" << i << " j:" << j << "} ";
    std::cout << '\n';
    bool p = false;
    for (size_t i = 0, e = vec.size(); i != e; ++i){
        for (size_t j = 0, je = vec[0].size(); j != je; ++j){
            p = false;
            for (auto [ci,cj]: coord) {
                if (ci == i && cj == j){
                    std::cout << '#';
                    p = true;
                    break;
                }
            }
            if (!p) std::cout << '.';
        }
        std::cout << '\n';
    }
    std::cout << "===============\n\n";
}


constexpr size_t el_count_r(const auto& vec, size_t i, size_t j){
    size_t c = 0;
    size_t isz = vec.size()-1;
    size_t jsz = vec[0].size()-1;
    size_t count_j = 0;
    size_t count_i = 0;
    for (size_t ki = i + 1, e = vec.size(); ki != e; ++ki){
        for (size_t kj = 0, kje = vec[0].size(); kj != kje; ++kj){
            if (vec[ki][kj] == '#'){
                count_j = kj > j ? kj - j : j - kj;
                count_i = ki > i ? ki - i : i - ki;
                if (
                (((i + count_j <= isz && j >= count_i && vec[i + count_j][j - count_i]) == '#')  &&
                (ki + count_j <= isz && kj >= count_i && vec[ki + count_j][kj - count_i] == '#')
                &&  (kj != j - count_i && i != ki + count_j) && ((kj - (j - count_i) == count_j) == (ki + count_j) - i)
                )
            ||
               ((i + count_j <= isz && j + count_i <= jsz && vec[i + count_j][j + count_i] == '#') &&
               (ki + count_j <= isz && kj + count_i <= jsz && vec[ki + count_j][kj + count_i] == '#'))
               &&  (kj != j + count_i && i != ki + count_j) && (((j + count_i) - kj) == (ki + count_j - i))
               ){
                    ++c;
#if 0
                    if   (((i + count_j <= isz && j >= count_i && vec[i + count_j][j - count_i]) == '#')  &&
                          (ki + count_j <= isz && kj >= count_i && vec[ki + count_j][kj - count_i] == '#')){
                        print(vec, std::vector<std::pair<size_t ,size_t>>{
                            {i, j}, {ki, kj}, {i + count_j, j - count_i}, {ki + count_j, kj - count_i}
                        });
                    } else {
                        print(vec, std::vector<std::pair<size_t ,size_t>>{
                                {i, j}, {ki, kj}, {i + count_j, j + count_i}, {ki + count_j, kj + count_i}
                        });
                    }
#endif
                }

            }
        }
    }
    return c;
}

constexpr size_t el_count(const auto& vec, size_t i, size_t j){
    size_t c = 0;
    size_t len = 0;
    size_t isz = vec.size()-1;
    for (size_t jb = j + 1, je = vec[0].size(); jb != je; ++jb){
        if (vec[i][jb] == '#'){
            len = jb - j;
            if (i + len > isz) continue;
            c += vec[i + len][j] == '#' && vec[i + len][jb] == '#';
        }
    }
    return c;
}

constexpr size_t square_count(const auto& vec){
    size_t count{};
    for (size_t i = 0, e = vec.size(); i != e; ++i){
        for (size_t j = 0, je = vec[0].size(); j != je; ++j){
            if (vec[i][j] == '#'){
              count += el_count(vec, i, j);
            }
        }
    }
    return count;
}

constexpr size_t square_count_r(const auto& vec){
    size_t count{};
    for (size_t i = 0, e = vec.size(); i != e; ++i){
        for (size_t j = 0, je = vec[0].size(); j != je; ++j){
            if (vec[i][j] == '#'){
                count += el_count_r(vec, i, j);
            }
        }
    }
    return count;
}

constexpr std::string_view s01 = 
R"(#...#
.....
.....
.....
#...#)";

constexpr std::string_view s02 = 
R"(.#..#
.....
.....
.#..#
.....)";

constexpr std::string_view s03 = 
R"(.....
.....
.##..
.##..
.....)";

constexpr std::string_view s04 = 
R"(#.###
.##.#
##.##
.#.#.
.##.#)";

constexpr std::string_view s10 = 
R"(#..#
.##.
.##.
#..#)";

constexpr std::string_view s11 = 
R"(#...#
.....
..#.#
.....
#.#.#)";


constexpr std::string_view s12 = 
R"(#...#..
.......
..#...#
.......
#...#..
.......
..#...#)";

constexpr std::string_view s13 = 
R"(.##..
.##.#
.....
#.##.
..##.)";

constexpr std::string_view s20 = 
R"(#.#.#
.....
#.#.#
.....
#.#.#)";

constexpr std::string_view s30 = 
R"(#####
#####
#####
#####
#####)";

constexpr std::string_view s40 = 
R"(.#...
....#
.....
#....
...#.)";

constexpr std::string_view s41 =
R"(..#..
.....
#...#
.....
..#..)";

constexpr std::string_view s42 =
R"(....#..
.......
#......
.......
......#
.......
..#....)";

constexpr std::string_view s43 =
R"(#..#..#
.......
.......
#..#..#
.......
.......
#..#..#)";

constexpr std::string_view s44 =
R"(..#....
....#..
.#....#
...#...
#....#.
..#....
....#..)";

constexpr std::string_view s45 =
R"(#.###
.##.#
##.##
.#.#.
.##.#)";

constexpr std::string_view s46 =
R"(#######
#######
#######
#######
#######
#######
#######)";

int main(){
    static_assert(square_count(read<slen(s01)>(s01)) == 1);
    static_assert(square_count(read<slen(s02)>(s02)) == 1);
    static_assert(square_count(read<slen(s03)>(s03)) == 1);
    static_assert(square_count(read<slen(s04)>(s04)) == 1);
    static_assert(square_count(read<slen(s10)>(s10)) == 2);
    static_assert(square_count(read<slen(s11)>(s11)) == 2);
    static_assert(square_count(read<slen(s12)>(s12)) == 2);
    static_assert(square_count(read<slen(s13)>(s13)) == 2);
    static_assert(square_count(read<slen(s20)>(s20)) == 5);
    static_assert(square_count(read<slen(s20)>(s30)) == 30);

    static_assert(square_count_r(read<slen(s40)>(s40)) == 1);
    static_assert(square_count_r(read<slen(s41)>(s41)) == 1);
    static_assert(square_count_r(read<slen(s42)>(s42)) == 1);
    static_assert(square_count_r(read<slen(s43)>(s43)) == 6);
    static_assert(square_count_r(read<slen(s44)>(s44)) == 6);
    static_assert(square_count_r(read<slen(s45)>(s45)) == 5);
    static_assert(square_count_r(read<slen(s46)>(s46)) == 196);

    auto s = read("/Users/prazd/Desktop/books/cpp/cpp/aoc/d3/input.txt");
    std::cout << "Res:" << square_count(s) << '\n';     // 402
    std::cout << "Res_r:" << square_count_r(s) << '\n'; // 1929
}