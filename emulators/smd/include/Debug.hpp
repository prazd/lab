#ifndef SEGAMEGADRIVE_DEBUG_H
#define SEGAMEGADRIVE_DEBUG_H
#include <string>
#include <sstream>
#include "SMD.hpp"
#include <iomanip>
#include <charconv>
#include "VDP.hpp"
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

struct HexViewer{
    Rectangle rec{};
    unsigned char* base{};
    ssize_t offset{};
    size_t lines{};
    size_t sz{};
    std::stringstream ss;
    std::string s;
    HexViewer(Rectangle rec, unsigned char* base, size_t sz, size_t lines = 10): rec(rec), base(base), sz(sz), lines(lines){}
    void handle(){
        for (size_t i = 0; i != lines; ++i){
            ss << PRINT_HEX_((offset + (i * 0x10)) % sz, 2) << ':';
            for (size_t j = 0; j != 0x10; ++j){
                ss << PRINT_HEX_(*(base + ((((i * 0x10) + j + offset)) % sz)), 2) << ' ';
            }
            ss << '\n';
        }
        // TODO: finish
        if (CheckCollisionPointRec(GetMousePosition(), rec)){
            if (IsKeyDown(KEY_DOWN))
                offset = (offset + 16) % sz;
            if (IsKeyDown(KEY_UP))
                offset = ((offset - 16) + sz) % sz;
        }
        s = ss.str();
        DrawRectangleLinesEx(rec, 1.f, BLACK);
        DrawText(s.c_str(), rec.x, rec.y, 11.f, BLACK);
        ss.str("");
    }
};

struct RegistersViewer {
    Rectangle rec;
    SMD& smd;
    std::stringstream ss;
    std::string s;
    enum Mode {M68k, VDP, ModesCount} mode = M68k;
    inline RegistersViewer(Rectangle rec, SMD& smd): rec(rec), smd(smd){}
    void handle(){
        if (CheckCollisionPointRec(GetMousePosition(), rec)){
            if (IsKeyPressed(KEY_LEFT))  mode = (Mode)((mode - 1 + ModesCount) % ModesCount);
            if (IsKeyPressed(KEY_RIGHT)) mode = (Mode)((mode + 1) % ModesCount);
        }
        switch (mode) {
            case M68k: {
                for (size_t i = 0; i != 8; ++i)
                    ss << "D" << i << ':' <<  PRINT_HEX_(smd.m68k.dregs[i], 8) << '\n';

                for (size_t i = 0; i != 8; ++i)
                    ss << "A" << i << ':' << PRINT_HEX_(smd.m68k.aregs[i], 8) << '\n';
                break;
            }
            case VDP: {
                for (size_t i = 0, e = std::size(smd.bus.vram_regs); i != e; ++i) {
                    ss << ((i != 0 && !(i & 0x3)) ? '\n' : ' ') << "r[" << i << "]:"
                       << PRINT_HEX_(smd.bus.vram_regs[i], 2);
                }
                break;
            }
        }
        s = ss.str();
        DrawText(s.c_str(), rec.x, rec.y, 12.f, BLACK);
        DrawRectangleLinesEx(rec, 1.f, BLACK);
        ss.str("");
    }
};

struct M68kDebbuger{
    Rectangle select_rec{};
    Rectangle win{};
    TextInput input;
    SMD& smd;
    std::string s;
    Button next_button{{},"next", WHITE, GREEN};
    Button step_button{{},"step", WHITE, GREEN};
    Button jump_button{{},"jmp", WHITE, GREEN};
    Button frame_step_button{{},"frame", WHITE, GREEN};
    Button reset_button{{},"reset", WHITE, GREEN};
    std::stringstream ss;
    std::stringstream ss_num;

//    bool is_running = false;

    inline M68kDebbuger(Rectangle win, SMD& smd): win(win), input({win.x, win.y-30, win.width, 30}),smd(smd){
        next_button.rec = {win.x, win.y + win.height, 40, 40};
        step_button.rec = {next_button.rec.x + 40, win.y + win.height, 40, 40};
        jump_button.rec = {step_button.rec.x + 40, win.y + win.height, 40, 40};
        frame_step_button.rec = {jump_button.rec.x + 40, win.y + win.height, 40, 40};
        reset_button.rec = {frame_step_button.rec.x + 40, win.y + win.height, 40, 40};
        select_rec = {win.x, win.y, win.width, 30};
    }
    void frame_step(){
        size_t tick_count = 0;
        do {
            smd.m68k.tick(smd.bus);
            ++tick_count;
            smd.bus.tick();
            smd.vdp.tick(smd.bus, smd.vbus);
            smd.vdp.tick(smd.bus, smd.vbus);
        } while(tick_count != 127840); // Master clock - 53MHz, M68k - 7.670454MHz
    }
    void step(){
        do {
            smd.m68k.tick(smd.bus); // master clock / 7
            smd.bus.tick();// todo: check
            smd.vdp.tick(smd.bus, smd.vbus); // master clock / 4
            smd.vdp.tick(smd.bus, smd.vbus);
        } while(!smd.m68k.instruction_finish);
    }
    inline void handle(){
        unsigned pc = smd.m68k.pc-4;
        auto rec = select_rec;
        for (size_t i = 0; i < 10; ++i){
            auto di = M68K::decode(M68K::read_mem(M68K::WORD, smd.cartridge.buffer.data() + pc));
            auto i_str = M68K::disassemble(di, pc, smd.cartridge.buffer.data());
            ss << ' ' <<  PRINT_HEX_(pc, 4) <<  ':' << i_str.data() << "\n\n\n";
            if (CheckCollisionPointRec(GetMousePosition(), rec)){
                DrawRectangleLinesEx(rec, 2.f, GREEN);
                if (IsMouseButtonPressed(0)) {ss_num << std::hex << pc; input.s = ss_num.str(); ss_num.str("");}
            }
            pc += di.i_sz;
            rec.y += 42;
        }

        if (frame_step_button.is_pressed()) frame_step();
        if (reset_button.is_down()){smd.reset();}
        if (step_button.is_pressed()) step();
        if (next_button.is_down()) step();
        if (jump_button.is_pressed()){
            unsigned addr{};
            std::from_chars(input.s.c_str(), input.s.c_str() + input.s.size(), addr, 16);
            while(smd.m68k.pc-4 != addr) step();
        }
        s = ss.str();
        DrawText(s.c_str(), win.x, win.y, 12.f, BLACK);
        DrawRectangleLinesEx(win, 1.f, BLACK);
        next_button.handle();
        step_button.handle();
        jump_button.handle();
        frame_step_button.handle();
        reset_button.handle();
        input.handle();
        ss.str("");
    }
};
#endif