#include <cassert>
#include <string>
#include <vector>
#include "raylib.h"
#include "VDP.hpp"


void colors_test(){
    std::vector<std::pair<std::string, unsigned short>> colors{
            {"black",     0x0000},
            {"white",     0xeee},
            {"gray",      0x888},
            {"dgray",     0x444},
            {"red",       0xe},
            {"green",     0xe0},
            {"yellow", 0xee},
            {"orange", 0x6e},
            {"blue", 0xe82}
    };

    size_t width = 800;
    size_t height = 800;
    size_t width_p = 40;
    size_t height_p = 40;
    size_t i = 0;
    size_t j = 0;
    InitWindow(width, height, "VDP test");
    while(!WindowShouldClose()){
        BeginDrawing();
        ClearBackground(WHITE);
        i = 0;
        j = 0;
        for (auto el: colors){
            DrawRectangle(j * width_p, i * height_p , width_p, height_p,  VDP::to_rgba(el.second));
            DrawText(el.first.data(), j * width_p, i * height_p,  12.f, PURPLE);
            if ((j + 1) * width_p >= width) {
                ++i;
                j = 0;
            } else ++j;
        }
        EndDrawing();
    }
    CloseWindow();
}

void scanline_tests(){
    auto res = VDP::generate_mem_access_step("((A~aaBSbb)*3 SS)*2");
    std::string s;
    for (auto el: res) s += VDP::mem_access_step_str[el];
    assert(s == "A~aaBSbbA~aaBSbbA~aaBSbbSSA~aaBSbbA~aaBSbbA~aaBSbbSS");
    auto res2 = VDP::generate_mem_access_step("Hssss AsaaBsbb ((A~aaBSbb)*3 AraaBSbb)*5 ~~ (s)*23 ~ (s)*11");
    for (auto el: res2) std::cout << VDP::mem_access_step_str[el];
}

// TODO: test draw 4BPP
int main(){
    scanline_tests();
}