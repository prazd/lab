#ifndef SEGAMEGADRIVE_VDP_H
#define SEGAMEGADRIVE_VDP_H
#include <stack>
#include <charconv>
#include "raylib.h"

#include "BUS.hpp"
struct VDP{
    enum ModeRegister1{
        MR1_DE=0,
        MR1_M3=1,
        MR1_M4=2,
        MR1_IE1=4,
        MRR1_L=5
    };
    enum ModeRegister2{
        MR2_M5=2,
        MR2_M2=3,
        MR2_M1=4,
        MR2_IE0=5,
        MR2_DE=6,
        MR2_VR=7,
    };
    enum ModeRegister3{
        MR3_HS=0, // (1 0) - HS1-HS2
        MR3_VS=2,
        MR3_IE=3
    };
    enum ModeRegister4{
        // +HS1-HS2 (
        MR4_RS0=2,
        MR4_LS=1,// (1 0) - LS1-LS0
        MR4_SH=3,
        MR4_EP=4,
        MR5_HS=5,
        MR5_VS=6,
        MR5_RS1=7,
    };
    enum StatusRegister{
        SR_PAL=0,
        SR_DMA=1,
        SR_HB=2,
        SR_VB=3,
        SR_OD=4,
        SR_SC=5,
        SR_SO=6,
        SR_VI=7,
        SR_F=8,
        SR_E=9,
    };

    enum Regs {
        R_Mode1 = 0,
        R_Mode2 = 1,
        R_PlaneANameTable = 2,
        R_WindowNameTable = 3,
        R_PlaneBNameTable = 4,
        R_SpriteTable = 5,
        R_SpritePatternBase = 6,
        R_BackgroundColor = 7,
        R_HInterruptCounter = 0xa,
        R_Mode3 = 0xb,
        R_Mode4 = 0xc,
        R_HScrollDataTable = 0xd,
        R_NametablePatternBase=0xe,
        R_AutoIncrement=0xf,
        R_PlaneSize=0x10,
        R_WindowPlaneHPos=0x11,
        R_WindowPlaneVPos=0x12,
        R_DMA_LengthLow=0x13,
        R_DMA_LengthHigh=0x14,
        R_DMA_SourceLow=0x15,
        R_DMA_SourceMid=0x16,
        R_DMA_SourceHigh=0x17,
    };


    struct PatternTableEntry{
        unsigned short data{};
        inline bool is_prio(){return data & 0x8000;}
        inline unsigned char pallete(){return (data >> 13) & 0x3;}
        inline unsigned char is_vertical_flip(){return data & 0x1000;}
        inline unsigned char is_horizontal_flip(){return data & 0x800;}
        inline unsigned short tile_index(){return (data & 0x7ff);}
    };

//    https://plutiedev.com/mirror/kabuto-hardware-notes#hv-counter
//    H40: Hssss AsaaBsbb ((A~aaBSbb)*3 AraaBSbb)*5 ~~ s*23 ~ s*11
//    H32: Hssss AsaaBsbb ((A~aaBSbb)*3 AraaBSbb)*4 ~~ s*13 ~ s*13 ~
    enum MemoryAccessStep{
        MA_HScroll,
        MA_A_NT,
        MA_A_PatternData,
        MA_B_NT,
        MA_B_PatternData,
        MA_SpriteTile,
        MA_SpritePixelData,
        MA_M68k_access,
        MA_Refresh,
    };

    static constexpr char mem_access_step_str[] = {
            'H', 'A', 'a', 'B', 'b', 'S', 's','~','r'
    };

    static inline auto generate_mem_access_step(std::string_view s) {
        std::vector<MemoryAccessStep> res;
        std::stack<size_t> prev_counter;
        std::stack<size_t> s_b;
        size_t counter = 0;
        ssize_t last_i = 0;
        for (ssize_t i = 0, e = s.size(); i != e; ++i) {
            switch (s[i]) {
                    case 'H': {
                        res.push_back(MA_HScroll);
                        break;
                    }
                    case 'A': {
                        res.push_back(MA_A_NT);
                        break;
                    }
                    case 'a': {
                        res.push_back(MA_A_PatternData);
                        break;
                    }
                    case 'B': {
                        res.push_back(MA_B_NT);
                        break;
                    }
                    case 'b': {
                        res.push_back(MA_B_PatternData);
                        break;
                    }
                    case 'S': {
                        res.push_back(MA_SpriteTile);
                        break;
                    }
                    case 's': {
                        res.push_back(MA_SpritePixelData);
                        break;
                    }
                    case '~': {
                        res.push_back(MA_M68k_access);
                        break;
                    }
                    case 'r': {
                        res.push_back(MA_Refresh);
                        break;
                    }
                    case '(': {
                        prev_counter.push(counter);
                        counter = 0;
                        s_b.push(i);
                        break;
                    }
                    case ')': {
                        last_i = s_b.top(); s_b.pop();
                        if (!prev_counter.empty()){
                            counter = prev_counter.top(); prev_counter.pop();
                        }
                        break;
                    }
                    case '*': {
                        auto begin = s.data() + i + 1;
                        auto end = begin;
                        size_t inc = 0;
                        while (!(end == s.data() + s.size() || *end == ' ' || (*end < '0' || *end > '9'))) {++end; ++inc;}
                        size_t c = 0;
                        std::from_chars(begin, end, c);
                        ++counter;
                        if (counter == c) {
                            counter = 0;
                            i += inc;
                        } else {
                            i = last_i-1;
                        }
                        break;
                    }
                    default:
                        break;
                }
            }

        return res;
    }


    unsigned char cram[1 << 7]{};
    unsigned char vsram[80]{};
    unsigned char sat_cache[640]{};

    static inline Color to_rgba(unsigned short v){
        unsigned char r = ((v & 0xe) << 4);
        unsigned char g = (((v >> 4) & 0xe) << 4);
        unsigned char b = (((v >> 8) & 0xe) << 4);
        return Color{r,g,b,0xff};
    }

    enum RAMCommand{
        CMD_VRAM_Read = 0,
        CMD_VRAM_Write = 1,
        CMD_CRAM_Write = 3,
        CMD_VSRAM_Read = 4,
        CMD_VSRAM_Write = 5,
        CMD_CRAM_Read = 8,
        CMD_VRAM_Write_and_DMA = 33,
        CMD_CRAM_Write_and_DMA = 35,
        CMD_VSRAM_Write_and_DMA = 37,
        CMD_VRAM_Copy_and_DMA = 48,
    };

    inline void write_w(auto mem, unsigned short address, unsigned short data){
        mem[address] = ((data) >> 8) & 0xff;
        mem[address + 1] = ((data)) & 0xff;
    }

    inline unsigned short read_w(auto mem, unsigned short address){
        return (((unsigned short)mem[address] << 8) | mem[address + 1]);
    }

    inline void handle_ram_access(BUS& bus, BUS::VDPData vd){
        switch (bus.vdp_code) {
            // TODO:
            case CMD_VRAM_Read:   {bus.vdp_r_buffer = read_w(bus.vram, vd.address); break;}
            case CMD_VRAM_Write:  {write_w(bus.vram, vd.address, vd.data); break;}
            case CMD_CRAM_Write:  {write_w(cram, vd.address, vd.data); break;}
            case CMD_VSRAM_Read:  {bus.vdp_r_buffer = read_w(vsram, vd.address); break;}
            case CMD_VSRAM_Write: {write_w(vsram, vd.address, vd.data); break;}
            case CMD_CRAM_Read:   {bus.vdp_r_buffer = read_w(cram, vd.address); break;}
            // TODO: DMA
            case CMD_VRAM_Write_and_DMA:  {write_w(bus.vram, vd.address, vd.data);  break;}
            case CMD_CRAM_Write_and_DMA:  {write_w(cram, vd.address, vd.data); break;}
            case CMD_VSRAM_Write_and_DMA: {write_w(vsram, vd.address, vd.data); break;}
            case CMD_VRAM_Copy_and_DMA:   {
                // TODO
                break;
            }
        }
    }

    // TODO:  Programming VDP registers, Accessing VDP RAM
};

#endif