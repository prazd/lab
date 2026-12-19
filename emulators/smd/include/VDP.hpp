#ifndef SEGAMEGADRIVE_VDP_H
#define SEGAMEGADRIVE_VDP_H
#include "raylib.h"
struct VDP{
    enum ModeRegister1{
        MR1_DE=0,
        MR1_M3=1,
        MR1_M4=2,
        MR1_IE1=4,
        MRR1_L=5
    };
    unsigned char mode_reg_1{};
    enum ModeRegister2{
        MR2_M5=2,
        MR2_M2=3,
        MR2_M1=4,
        MR2_IE0=5,
        MR2_DE=6,
        MR2_VR=7,
    };
    unsigned char mode_reg_2{};

    enum ModeRegister3{
        MR3_HS=0, // (1 0) - HS1-HS2
        MR3_VS=2,
        MR3_IE=3
    };
    unsigned char mode_reg_3{};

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
    unsigned char mode_reg_4{};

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
    unsigned short status_register{};

    unsigned char plane_a_name_table{};
    unsigned char window_name_table{};
    unsigned char plane_b_name_table{};
    unsigned char sprite_name_table{};
    unsigned char background_color{};
    unsigned char horizontal_interrupt{};
    unsigned char horizontal_scroll_data_location{};
    unsigned char increment_value{};
    unsigned char plane_size{};
    unsigned char window_plane{};
    unsigned short dma_length{};
    // TODO: check
    unsigned short dma_source1{};
    unsigned char dma_source2{};


    unsigned char cram[1 << 7]{};
    unsigned char vsram[80]{};
    unsigned char sat_cache[640]{};

    static inline Color to_rgba(unsigned short v){
        unsigned char r = ((v & 0xe) << 4);
        unsigned char g = (((v >> 4) & 0xe) << 4);
        unsigned char b = (((v >> 8) & 0xe) << 4);
        return Color{r,g,b,0xff};
    }
    // TODO:  Programming VDP registers, Accessing VDP RAM
};

#endif