#ifndef SEGAMEGADRIVE_DEBUG_H
#define SEGAMEGADRIVE_DEBUG_H
#include <string>
#include <sstream>
#include <iomanip>
#include <charconv>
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

struct TextInput{
    Rectangle rec;
    std::string s;
    std::stringstream ss;
    std::string res;
    bool del_down_mode = false;
    unsigned char counter = 0;
    TextInput(Rectangle rec): rec(rec){}
    inline void del_hanle(){
        if (IsKeyDown(KEY_BACKSPACE) && !del_down_mode && counter++ == 30)
            del_down_mode = true;
        if ((del_down_mode && IsKeyDown(KEY_BACKSPACE)) || IsKeyPressed(KEY_BACKSPACE)) pop();
        if (IsKeyUp(KEY_BACKSPACE)) {counter = 0; del_down_mode = false;}
    }
    inline bool is_mouse_on(){return CheckCollisionPointRec(GetMousePosition(), rec);}
    inline void add(char c){s.push_back(c);}
    inline void pop(){if (!s.empty()) s.pop_back();}
    inline void input_update(){
        if (!is_mouse_on()) return;
        del_hanle();
        if (auto c = GetCharPressed(); c) add(c);
    }
    inline void handle(){
        input_update();
        ss << ' ' << s;
        if (is_mouse_on()) ss << " |";
        res = ss.str();
        DrawRectangleLinesEx(rec, 1.f, BLACK);
        DrawText(res.c_str(), rec.x, rec.y, 11.f, BLACK);
        ss.str("");
    }
};

struct M68kDebbuger{
    Rectangle select_rec{};
    Rectangle win{};
    TextInput input;
    BUS& bus;
    Cartridge& cartridge;
    M68K& m68k;
    std::string s;
    Button next_button{{},"next", WHITE, GREEN};
    Button jump_button{{},"jmp", WHITE, GREEN};
    std::stringstream ss;
    std::stringstream ss_num;
    inline M68kDebbuger(Rectangle win, Cartridge& cartridge, M68K& m68k, BUS& bus): win(win), input({win.x, win.y-30, win.width, 30}),
                                                                             m68k(m68k), cartridge(cartridge), bus(bus) {
        next_button.rec = {win.x, win.y + win.height, 40, 40};
        jump_button.rec = {next_button.rec.x + 40, win.y + win.height, 40, 40};
        select_rec = {win.x, win.y, win.width, 30};
    }
    inline void handle(){
        unsigned pc = m68k.pc-4;
        auto rec = select_rec;
        for (size_t i = 0; i < 10; ++i){
            auto di = M68K::decode(M68K::read_mem(M68K::WORD, cartridge.buffer.data() + pc));
            auto i_str = M68K::disassemble(di, pc, cartridge.buffer.data());
            ss << ' ' <<  PRINT_HEX_(pc, 4) <<  ':' << i_str.data() << "\n\n\n";
            if (CheckCollisionPointRec(GetMousePosition(), rec)){
                DrawRectangleLinesEx(rec, 2.f, GREEN);
                if (IsMouseButtonPressed(0)) {ss_num << std::hex << pc; input.s = ss_num.str(); ss_num.str("");}
            }
            pc += di.i_sz;
            rec.y += 42;
        }
        if (next_button.is_pressed()) m68k.step(bus);
        if (jump_button.is_pressed()){
            unsigned addr{};
            std::from_chars(input.s.c_str(), input.s.c_str() + input.s.size(), addr, 16);
            while(m68k.pc-4 != addr) m68k.step(bus);
        }
        s = ss.str();
        DrawText(s.c_str(), win.x, win.y, 12.f, BLACK);
        DrawRectangleLinesEx(win, 1.f, BLACK);
        next_button.handle();
        jump_button.handle();
        input.handle();
        ss.str("");
    }
};
#endif