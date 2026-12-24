#include <cassert>
#include <string>
#include <vector>
#include <sstream>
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

void draw_tiles(const auto& arr){
    auto base = (unsigned char*)arr.data();
    // 669415
    // 0xFF0540
    size_t tile_w = 10;
    size_t tile_h = 10;
    size_t pos_i = 0;
    size_t pos_j = 0;
    size_t width_p = 10;
    size_t height_p = 10;
    size_t width = tile_w * (width_p * 8);
    size_t height = tile_h * height_p * 8;
    size_t tile_offset_base = 0;
    unsigned char* tile_base_ptr = base;
    unsigned char* prev_tile_ptr = base;
    unsigned char* tile_ptr = tile_base_ptr;

    InitWindow(width, height, "Tiles");
    auto inc_line = [&](auto& ptr){
        ptr = (ptr == base + arr.size()-1) ? (base) : ptr + (32 * 10);
    };
    auto dec_line = [&](auto& ptr){
        ptr = (ptr == base) ? (base + arr.size()-1) : ptr - (32 * 10);
    };

    bool show_grid = false;
    std::stringstream ss;
    std::string s;
    SetTargetFPS(60);

    // TODO: debug
    while(!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(WHITE);
        prev_tile_ptr = tile_base_ptr;
        pos_i = 0;
        pos_j = 0;
        bool l_p = true;
        for (size_t i = 0; i != tile_h; ++i) {
            tile_offset_base = 0;
            for (size_t ti = 0; ti != 8; ++ti) {
                tile_ptr = prev_tile_ptr + tile_offset_base;
                for (size_t j = 0; j != tile_w; ++j) {
                    for (size_t tj = 0; tj != 8; ++tj) {
                        DrawRectangle(pos_j * width_p, pos_i * height_p, width_p, height_p,
                                      VDP::to_rgba(l_p ? *tile_ptr & 0xf : ((*tile_ptr) >> 4) & 0xf));
                        l_p = !l_p;
                        tile_ptr += !l_p;
                        if ((pos_j + 1) * width_p >= width) {
                            ++pos_i;
                            pos_j = 0;
                        } else ++pos_j;
                    }
                    tile_ptr += 32;
                }
                tile_offset_base += 4;
            }
            prev_tile_ptr += (32 * 10);
        }

        pos_i = 0;
        pos_j = 0;

        if (show_grid){
            for (size_t i = 0; i != height; i += height_p){
                for (size_t j = 0; j != width; j += width_p){
                    DrawRectangleLinesEx({(float)(pos_j * width_p), (float)(pos_i * width_p), (float)width_p, (float)height_p}, 0.25f, WHITE);
                    ++pos_j;
                }
                pos_j = 0;
                ++pos_i;
            }
        }

        if (IsKeyDown(KEY_DOWN))
            inc_line(tile_base_ptr);
        if (IsKeyDown(KEY_UP))
            dec_line(tile_base_ptr);
        if (IsKeyPressed(KEY_S))
            show_grid = !show_grid;
        ss << "OFFSET:" << (tile_base_ptr - base);
        s = ss.str();
        DrawText(s.data(), 0, 0, 10.f, WHITE);
        ss.str("");
        EndDrawing();
    }
}

// TODO: test draw 4BPP
int main(){
    scanline_tests();
    draw_tiles(read_file("/Users/prazd/Desktop/dev/sonic_vram_save.bin"));
}