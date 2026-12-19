#include "raylib.h"
#include "VDP.hpp"
#include <string>
#include <vector>
int main(){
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