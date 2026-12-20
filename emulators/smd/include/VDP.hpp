#ifndef SEGAMEGADRIVE_VDP_H
#define SEGAMEGADRIVE_VDP_H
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

    void update_vdp_ram(BUS& bus, unsigned val){
        auto cmd = (((val >> 4) & 0xf) << 2) | ((val >> 30) & 0x3);
        switch (cmd) {
            // TODO:
            case CMD_VRAM_Read: break;
            case CMD_VRAM_Write: break;
            case CMD_CRAM_Write: break;
            case CMD_VSRAM_Read: break;
            case CMD_VSRAM_Write: break;
            case CMD_CRAM_Read: break;
            case CMD_VRAM_Write_and_DMA: break;
            case CMD_CRAM_Write_and_DMA: break;
            case CMD_VSRAM_Write_and_DMA: break;
            case CMD_VRAM_Copy_and_DMA: break;
        }
    }

    // TODO:  Programming VDP registers, Accessing VDP RAM
};

#endif