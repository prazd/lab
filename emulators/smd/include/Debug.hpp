#ifndef SEGAMEGADRIVE_DEBUG_H
#define SEGAMEGADRIVE_DEBUG_H
#include <string>
#include <sstream>
#include <iomanip>
#include "BUS.hpp"
#include "CPU.hpp"
#include "raylib.h"
struct Button {
    Rectangle rec{};
    std::string text;
    Color button_color{};
    Color button_pressed_color{};
    inline bool is_down()const{return CheckCollisionPointRec(GetMousePosition(), rec) && IsMouseButtonDown(0);}
    inline bool is_pressed()const{return CheckCollisionPointRec(GetMousePosition(), rec) && IsMouseButtonPressed(0);}
    inline void handle(){
        DrawRectangle(rec.x,rec.y,rec.width, rec.height, is_pressed() || is_down() ? button_pressed_color : button_color);
        DrawRectangleLinesEx(rec, 1.f, BLACK);
        DrawText(text.data(), rec.x+rec.width/3, rec.y+rec.height/2, 10.f, BLACK);
    }
};

struct M68kDebbuger{
    Rectangle win{};
    BUS& bus;
    Cartridge& cartridge;
    M68K& m68k;
    std::string s;
    Button next_button{{},"next", WHITE, GREEN};
    std::stringstream ss;
    M68kDebbuger(Rectangle win, Cartridge& cartridge, M68K& m68k, BUS& bus): win(win), m68k(m68k), cartridge(cartridge), bus(bus){
        next_button.rec = {win.x, win.y + win.height, 40, 40};
    }
    void handle(){
        unsigned pc = m68k.pc-4;
        for (size_t i = 0; i < 10; ++i){
            auto di = M68K::decode(M68K::read_mem(M68K::WORD, (unsigned char*)(cartridge.buffer.data() + pc)));
            auto i_str = M68K::disassemble(di, pc, (unsigned char*)(cartridge.buffer.data()));
            ss << PRINT_HEX_(pc, 4) <<  ':' << i_str.data() << "\n\n";
            pc += di.i_sz;
        }
        if (next_button.is_pressed()) m68k.step(bus);
        s = ss.str();
        DrawText(s.c_str(), win.x, win.y, 12.f, BLACK);
        DrawRectangleLinesEx(win, 1.f, BLACK);
        next_button.handle();
        ss.str("");
    }
};
#endif