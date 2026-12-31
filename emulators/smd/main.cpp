#include "raylib.h"
#include <CPU.hpp>
#include <Cartridge.hpp>
#include <iostream>
#include <string_view>
#include <bitset>
#include "SMD.hpp"
#if DEBUG_MODE
#include "Debug.hpp"
#endif
constexpr size_t HEIGHT = 800;
constexpr size_t WIDTH = 1000;

int main(){
#if DEBUG_MODE
    InitWindow(WIDTH, HEIGHT, "Debug");
    SMD smd("/Users/prazd/Desktop/dev/megadrive_samples/1_hello_world/hello.bin");
    M68kDebbuger m68k_db({0,30,200,410}, smd);
    HexViewer vram_hv({300,30,300,200}, smd.vbus.vram, sizeof(smd.vbus.vram));
    RegistersViewer rv({300,300,300,200}, smd);
    std::fill(std::begin(smd.vbus.vram), std::end(smd.vbus.vram), 0xff); // for test
    SetTargetFPS(60);
    while(!WindowShouldClose()){
        BeginDrawing();
        ClearBackground(WHITE);
        m68k_db.handle();
        vram_hv.handle();
        rv.handle();
        EndDrawing();
    }
    CloseWindow();
#endif
#if 0
    InitWindow(WIDTH, HEIGHT, "SegaMegaDrive");
    while(!WindowShouldClose()){
        BeginDrawing();
            ClearBackground(WHITE);
        EndDrawing();
    }
    CloseWindow();
#endif

    // TODO: check tst
//    SMD smd("/Users/prazd/Desktop/dev/m68k_inst_speed/test_inst_speed.bin");
//    size_t x = 0;
//    while (std::cin >> x)
//for (size_t i = 0; i < 2; ++i)
//        smd.print_instruction();
}
