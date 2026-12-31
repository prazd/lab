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
        SR_HBLank=2,
        SR_VBLank=3,
        SR_ODD=4,
        SR_SpriteCollision=5,
        SR_SpriteOverflow=6,
        SR_VIntPending=7,
        SR_FIFO_full=8,
        SR_FIFO_empty=9,
    };

    Color screen_h40[constants::H40_PIXEL_WIDTH * constants::H40_PIXEL_HEIGHT]{};
    Color screen_h32[constants::H32_PIXEL_WIDTH * constants::H32_PIXEL_HEIGHT]{};

    enum VRAMReq{
        VRAM_Unused,
        VRAM_Wait_H, VRAM_Wait_L,
    } vram_req = VRAM_Unused;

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

    inline unsigned read_src_dma_addr(const BUS& bus)const{
        return  (((unsigned)bus.vram_regs[R_DMA_SourceHigh] & 0x7f) << 16) | (((unsigned)bus.vram_regs[R_DMA_SourceMid]) << 8) | bus.vram_regs[R_DMA_SourceLow];
    }

    inline unsigned short read_dma_length(const BUS& bus)const{
        return  (((unsigned short)bus.vram_regs[R_DMA_LengthHigh]) << 8) | bus.vram_regs[R_DMA_LengthLow];
    }

    inline unsigned short read_source_lm(const BUS& bus)const{
        return  (((unsigned short)bus.vram_regs[R_DMA_SourceMid]) << 8) | bus.vram_regs[R_DMA_LengthLow];
    }

    inline void dec_dma_length_regs(BUS& bus){
        update_as_word( bus.vram_regs[R_DMA_LengthLow], bus.vram_regs[R_DMA_LengthHigh], dec_as_word);
    }

    inline void inc_dma_source_regs(BUS& bus){
        update_as_word(bus.vram_regs[R_DMA_SourceLow], bus.vram_regs[R_DMA_SourceMid], inc_as_word);
    }

    enum DMAMode{
        DMA_m68k_to_vdp,
        DMA_vram_fill,
        DMA_vram_copy,
        Unknown,
    };

    inline DMAMode read_dma_mode(BUS& bus) const {
        auto r = bus.vram_regs[R_DMA_SourceHigh];
        if (!(r & 0x80)) return DMA_m68k_to_vdp;
        if ((r >> 6) == 0x2) return DMA_vram_fill;
        if ((r >> 6) == 0x3) return DMA_vram_copy;
        return Unknown;
    }


    struct PatternTableEntry{
        unsigned short data{};
        inline bool is_prio(){return data & 0x8000;}
        inline unsigned char pallete(){return (data >> 13) & 0x3;}
        inline unsigned char is_vertical_flip(){return data & 0x1000;}
        inline unsigned char is_horizontal_flip(){return data & 0x800;}
        inline unsigned short tile_index(){return (data & 0x7ff);}
    };

//    https://plutiedev.com/mirror/kabuto-hardware-notes#hv-counter
      static constexpr std::string_view H40_str  = "Hssss AsaaBsbb ((A~aaBSbb)*3 AraaBSbb)*5 ~~ (s)*23 ~ (s)*11";
      static constexpr std::string_view H32_str  = "Hssss AsaaBsbb ((A~aaBSbb)*3 AraaBSbb)*4 ~~ (s)*13 ~ (s)*13 ~";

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

    static inline std::vector<MemoryAccessStep> generate_mem_access_step(std::string_view s) {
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

    static inline const auto H40_cmd_list = generate_mem_access_step(H40_str);
    static inline const auto H32_cmd_list = generate_mem_access_step(H32_str);

    enum MemAccessMode{H40, H32} mem_mode = H40;
    enum TileMode{TM_8x8, TM_8x16};
    size_t mem_access_i = 0;
    unsigned short vcounter = 0; // TODO: check
    unsigned short x_pos = 0;
    unsigned short fine_h_scroll_a = 0;
    unsigned short fine_h_scroll_b = 0;

    unsigned short hscroll_a = 0;
    unsigned short hscroll_b = 0;
    unsigned short row_in_tile = 0;

    bool tile_h_read{};
    unsigned short h_tile{};

    SimpleDequeT<unsigned char,16> a_plane_pixels;
    SimpleDequeT<unsigned char,16> b_plane_pixels;

    PatternTableEntry pe{};

    inline auto get_lsm_data(BUS& bus){
        switch ((bus.vram_regs[R_Mode4] >> 1) & 0x3){
            case 0x0:
            case 0x1:
            case 0x2: return std::tuple(TM_8x8, 0x3ff);
            default:
                return std::tuple(TM_8x16, 0x7ff);
        }
    }

    inline auto r_plane_size(unsigned char v){
        switch(v){
            case 0x0:
            case 0x1:
                return 0x1f;
            case 0x2: return 0x3f;
            case 0x3: return 0x7f;
        }
    }

    inline auto r_plane_size_by_reg(BUS& bus){
        auto v = bus.vram_regs[R_PlaneSize];
        return std::tuple(r_plane_size(v & 0x3), r_plane_size((v >> 4) & 0x3));
    }

    auto read_pattern_data(auto& q){
        auto addr = (pe.tile_index() * 32) + ((vcounter & 0x7) * 4); // TODO: Interlace mode,2x vertical resolution
        if (!tile_h_read)
            h_tile = ((unsigned short)vsram[addr] << 8) | vsram[addr+1];
        else {
            auto l_tile = ((unsigned short)vsram[addr+2] << 8) | vsram[addr+3];
            auto tile = ((unsigned)h_tile << 16) | l_tile;
            if (pe.is_horizontal_flip()) tile = reverse_nibbles(tile);
            for (size_t i = 0; i != 8; ++i){
                q.push_back((tile & 0xf) | (pe.pallete() << 4) | (pe.is_prio() << 6));
                tile >>= 4;
            }
        }
        tile_h_read = !tile_h_read;
    }

    inline void mem_access_step(BUS& bus, VBUS& vbus){
        switch (mem_mode == H40 ? (H40_cmd_list[mem_access_i]) : H32_cmd_list[mem_access_i]) {
            case MA_HScroll: {
                break;
                // TODO: debug
                auto addr = ((bus.vram_regs[R_HScrollDataTable] & 0x3f) << 10);
                unsigned short offset = 0;
                switch (bus.vram_regs[R_Mode3] & 0x3) {
                    case 0x0: {offset = 0; break;}
                    case 0x1: {offset = vcounter & 0x7; break;}
                    case 0x2: {offset = vcounter & 0xf8; break;}
                    default:
                        {offset = vcounter; break;}
                }
                offset *= 4; // 4 bytes entry (2 - a info, 2 - b info)
                hscroll_a = (((unsigned short)vsram[addr + offset] << 8) | vsram[addr+offset+1]);
                hscroll_b = (((unsigned short)vsram[addr+offset+2] << 8) | vsram[addr+offset+3]);
                break;
            }
            case MA_A_NT: {
                break;
                // TODO: debug
                auto addr = ((((unsigned short)(bus.vram_regs[R_PlaneANameTable])) & 0x38)) << 10;
                unsigned short vscroll = 0;
                if (!(bus.vram_regs[R_Mode3] & 0x4)){
                    vscroll = (((unsigned short)vsram[0] << 8) | vsram[1]); // TODO: add mode1
                } else {
                    /*TODO*/
                }
                auto [tm, vsram_mask] = get_lsm_data(bus);
                auto fine_y = (vscroll + vcounter) & vsram_mask;
                auto tile_y = fine_y >> 3;
                row_in_tile = fine_y & 0x7;
                auto fine_x = x_pos - hscroll_a; // TODO: check
                auto tile_x = fine_x >> 3; // TODO: check
                fine_h_scroll_a = hscroll_a & 0xf;
                auto [width,height] = r_plane_size_by_reg(bus);
                tile_x &= width;
                tile_y &= height;
                auto h = addr + (tile_y * ((width + 1) * 2)) + (tile_x * 2);
                pe.data = ((unsigned short)vsram[h] << 8) | vsram[h+1];
                break;
            }

            case MA_A_PatternData:{
                // tile - 8x8 pixels
                // Pixel - 4BPP
                // 8 pixels - 32bit
                // tile - 32 bytes
                read_pattern_data(a_plane_pixels);
                break;
            }
            case MA_B_PatternData: {
                read_pattern_data(b_plane_pixels);
                break;
            }
            case MA_B_NT: {
                break;
                // TODO: debug
                auto addr = ((((unsigned short)(bus.vram_regs[R_PlaneBNameTable])) & 0x38)) << 10;
                unsigned short vscroll = 0;
                if (!(bus.vram_regs[R_Mode3] & 0x4)){
                    vscroll = (((unsigned short)vsram[1] << 8) | vsram[2]); // TODO: add mode1
                } else {
                    /*TODO*/
                }
                auto [tm, vsram_mask] = get_lsm_data(bus);
                auto fine_y = (vscroll + vcounter) & vsram_mask;
                auto tile_y = fine_y >> 3;
                row_in_tile = fine_y & 0x7;
                auto fine_x = x_pos - hscroll_b; // TODO: check
                auto tile_x = fine_x >> 3; // TODO: check
                fine_h_scroll_a = hscroll_b & 0xf;
                auto [width,height] = r_plane_size_by_reg(bus);
                tile_x &= width;
                tile_y &= height;
                auto h = addr + (tile_y * ((width + 1) * 2)) + (tile_x * 2);
                pe.data = ((unsigned short)vsram[h] << 8) | vsram[h+1];
                break;
            }

            case MA_M68k_access: {
                if (!bus.vdp_w_buffer.empty()){
                    handle_w_ram_access(bus, vbus, bus.vdp_w_buffer.front());
                    if (!vram_write_in_progress) bus.vdp_w_buffer.pop_front(); // TODO: check
                } else if (bus.read_vdp_mem){
                    bus.read_vdp_mem = false;
                    handle_r_ram_access(bus, vbus);
                }
                break;
            }
            case MA_SpriteTile: break;
            case MA_SpritePixelData: break;
            case MA_Refresh: break;
        }
        // TODO: check
//        mem_access_i = (mem_access_i + 1) % (mem_mode == H40 ? (std::size(H40_cmd_list)) : std::size(H32_cmd_list));
    }

    Color* screen{};
    size_t screen_w{};
    size_t screen_h{};
    bool last_val = false;

    // TODO: finish
    bool is_hblank = false;
    bool is_vblank = false;
    bool is_sprite_collision = false;
    bool is_sprite_overflow = false;
    bool is_vint_pending = false;

    inline void update_status_register(BUS& bus){
        bus.vram_status_reg = 0;
        bus.vram_status_reg |= (0 << SR_PAL); // TODO: check
        bus.vram_status_reg |= (dma_in_progress << SR_DMA);
        bus.vram_status_reg |= (is_hblank << SR_HBLank);
        bus.vram_status_reg |= (is_vblank << SR_VBLank);
        bus.vram_status_reg |= (0 << SR_ODD); // TODO: odd part frame - interlace
        bus.vram_status_reg |= (is_sprite_overflow << SR_SpriteCollision);
        bus.vram_status_reg |= (is_sprite_overflow << SR_SpriteOverflow);
        bus.vram_status_reg |= (is_vint_pending << SR_VIntPending);
        bus.vram_status_reg |= ((bus.vdp_w_buffer.size() == 4) << SR_FIFO_full);
        bus.vram_status_reg |= (bus.vdp_w_buffer.empty() << SR_FIFO_empty);
    }
    inline void update_screen(BUS& bus){
        // TODO: check
        auto v = bus.vram_regs[R_Mode4];
        auto h = v & 0x80;
        auto l = v & 0x1;
        // TODO: check
        if ((!h && !l) && last_val){
            screen = screen_h32;
            screen_w = constants::H32_PIXEL_WIDTH;
            screen_h = constants::H32_PIXEL_HEIGHT;
            last_val = false;
        } else {
            screen = screen_h40;
            screen_w = constants::H40_PIXEL_WIDTH;
            screen_h = constants::H40_PIXEL_HEIGHT;
            last_val = true;
        }
    }


    size_t pixel_i = 0;
    bool is_drawing = false;
    inline void pixel_draw(){
        // priority:
        // Sprite - high(1)
        // PlaneA/Window - high(1)
        // PlaneB - high(1)
        // Sprite - low(0)
        // PlaneA/Window - low(0)
        // PlaneB - low(0)
        // Backdrop
        if (!is_drawing) return; // TODO: check
        unsigned char a_pixel{}; // empty
        unsigned char b_pixel{};
        unsigned char cram_i{};
        if (!a_plane_pixels.empty()){
            a_pixel = a_plane_pixels.front(); a_plane_pixels.pop_front();
        }
        if (!b_plane_pixels.empty()){
            b_pixel = b_plane_pixels.front(); b_plane_pixels.pop_front();
        }
        if (a_pixel & 0x40){
            cram_i = a_pixel;
        } else if (b_pixel & 0x40){
            cram_i = b_pixel;
        } else { // TODO: finish
            cram_i = a_pixel;
        }
        screen[pixel_i++] = to_rgba_cram_e(cram[cram_i]);
    }

    unsigned short px = 0;
    unsigned short py = 0;
    unsigned short scanline_tick{};
    size_t ticks_count{};

    // TODO: finish
    inline void tick(BUS& bus, VBUS& vbus){
        update_status_register(bus);
        update_screen(bus);
        if (!(ticks_count & 0x3)){
            mem_access_step(bus, vbus);
            ++mem_access_i;
        }
        if (!(ticks_count & 0x1)){
            if (scanline_tick < screen_w) {pixel_draw(); ++px;}
            else if (scanline_tick >= 321 && scanline_tick < 334){
                // Right border
            } else if (scanline_tick >= 334 && scanline_tick < 407){
                // TODO: HBlank
            } else if (scanline_tick >= 407 && scanline_tick < 420){
                // Left border
            } else {
                // Next line
                ++py;
                if (py == screen_h){
                    mem_access_i = 0;
                    scanline_tick = 0;
                    py = 0;
                    px = 0;
                    pixel_i = 0;
                    // ...
                }
                scanline_tick = 0;
                mem_access_i = 0;
                px = 0;
            }
            vbus.tick();
            ++scanline_tick;
        }
        ++ticks_count;
    }

    unsigned short cram[1 << 6]{}; // 9bit
    unsigned char vsram[80]{};
    unsigned char sat_cache[640]{};

    static inline Color to_rgba(unsigned short v){
        unsigned char r = ((v & 0xe) << 4);
        unsigned char g = (((v >> 4) & 0xe) << 4);
        unsigned char b = (((v >> 8) & 0xe) << 4);
        return Color{r,g,b,0xff};
    }

    // bbbgggrrr
    static inline Color to_rgba_cram_e(unsigned short v){
        unsigned char r = ((v & 0x7) << 5);
        unsigned char g = (((v >> 3) & 0x7) << 5);
        unsigned char b = (((v >> 6) & 0x7) << 5);
        return Color{r,g,b,0xff};
    }

    enum VDPMemory {VRAM, CRAM, VSRAM};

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

    bool dma_in_progress = false;
    unsigned dma_src_addr{};
    unsigned short dst_addr{};
    unsigned short fill_value = 0;
    unsigned char dma_auto_inc{};
    BUS::VDPData vdp_w_data{};
    DMAMode dma_mode{};
    size_t dma_index = 0;
    RAMCommand dma_ram_cmd{};
    bool m68k_to_fetch = false;
    bool fill_first_written_h = false;
    bool fill_first_written_l = false;
    bool vdp_data_fetched = false;
    bool vram_copy_read = false;
    VDPMemory dma_vdp_mem = VRAM;

    inline void dma_tick(BUS& bus, VBUS& vbus, unsigned char* base, unsigned addr){
        if (dma_mode == DMA_m68k_to_vdp) {
            if (bus.r_in_progress) return;
            if (dma_vdp_mem == VRAM){
                if (!m68k_to_fetch) {
                    vdp_w_data = bus.vdp_w_buffer.front();
                    bus.vdp_w_buffer.pop_front();
                    vbus.w_req(vdp_w_data.address, vdp_w_data.data >> 8);
                    m68k_to_fetch = true;
                    return;
                } else {
                    vbus.w_req(vdp_w_data.address + 1, vdp_w_data.data);
                    m68k_to_fetch = false;
                }
            } else {
                if (dma_vdp_mem == CRAM){
                    // TODO: check
                    vdp_w_data = bus.vdp_w_buffer.front(); bus.vdp_w_buffer.pop_front();
                    cram[vdp_w_data.address] = (vdp_w_data.data >> 8);
                    cram[vdp_w_data.address + 1] = (vdp_w_data.data >> 8);
                } else if (dma_vdp_mem == VSRAM){
                    vdp_w_data = bus.vdp_w_buffer.front(); bus.vdp_w_buffer.pop_front();
                    vsram[vdp_w_data.address] = (vdp_w_data.data >> 8);
                    vsram[vdp_w_data.address + 1] = (vdp_w_data.data >> 8);
                }
            }
            dec_dma_length_regs(bus);
            if (!read_dma_length(bus)) dma_in_progress = false;
            else
                bus.vdp_m68k_read_req(dma_src_addr + 2,
                                      BUS::VDPData{.address = (unsigned short) (dst_addr + dma_auto_inc),
                                              .code = (unsigned char) dma_ram_cmd});

        } else if (dma_mode == DMA_vram_fill){
            if (!vdp_data_fetched){
                if (bus.vdp_w_buffer.empty()) return;
                vdp_w_data = bus.vdp_w_buffer.front();  bus.vdp_w_buffer.pop_front();
                vdp_data_fetched = true;
            } else {
                bool is_odd = vdp_w_data.address & 0x1;
                auto l = vdp_w_data.data & 0xff;
                auto h = vdp_w_data.data >> 8;
                if (!fill_first_written_h){
                    vbus.w_req(is_odd ?
                                    vdp_w_data.address-1 : vdp_w_data.address, is_odd ? l : h);
                    fill_first_written_h = true;
                    return;
                } else if (!fill_first_written_l){
                    vbus.w_req(is_odd ?
                                    vdp_w_data.address : vdp_w_data.address + 1, is_odd ? h : l);
                    fill_first_written_l = true;
                } else {
                    vbus.w_req(vdp_w_data.address + dma_index, vdp_w_data.data >> 8);
                }
                dec_dma_length_regs(bus);
                if (!read_dma_length(bus)) {vdp_data_fetched = false; dma_in_progress = false;}
                dma_index += dma_auto_inc; // TODO: check
            }
        } else if (dma_mode == DMA_vram_copy){
            if (!vram_copy_read){
                vbus.r_req(read_source_lm(bus));
                inc_as_word(bus.vram_regs[R_DMA_SourceLow], bus.vram_regs[R_DMA_SourceMid]);
                vram_copy_read = true;
            } else {
                vbus.w_req(dst_addr, vbus.value);
                dst_addr += dma_auto_inc;
                dec_dma_length_regs(bus);
                vram_copy_read = false;
                if (!read_dma_length(bus)) dma_in_progress = false;
            }
        }
        if (!dma_in_progress) {bus.dma_bus_request = false; dma_in_progress = false;}
    }

    // DMA_m68k_to_vdp
    inline void start_dma(BUS& bus, VBUS& vb, unsigned addr, RAMCommand rcmd){
        if (!(bus.vram_regs[1] & 0x10)) return; // TOOD: check
        dma_mode = read_dma_mode(bus);
        dma_auto_inc = bus.vram_regs[R_AutoIncrement];
        dst_addr = addr;
        dma_ram_cmd = rcmd; // TODO: check
        if (dma_mode == DMA_m68k_to_vdp){
            bus.dma_bus_request = true;
            dma_src_addr = read_src_dma_addr(bus);
            bus.vdp_m68k_read_req(dma_src_addr, BUS::VDPData{.address = dst_addr, .code = (unsigned char)dma_ram_cmd});
        }
        dma_in_progress = true;
    }

    bool vram_write_in_progress = false;

    inline void handle_w_ram_access(BUS& bus, VBUS& vbus, BUS::VDPData vd){
        switch (vd.code) {
            case CMD_VRAM_Write:  {
                switch (vram_req) {
                    case VRAM_Unused: {
                        vram_write_in_progress = true;
                        vbus.w_req(vd.address, (vd.data >> 8));
                        vram_req = VRAM_Wait_H;
                        break;
                    }
                    case VRAM_Wait_H: {
                        vbus.w_req(vd.address + 1, vd.data & 0xff);
                        vram_req = VRAM_Unused;
                        vram_write_in_progress = false;
                        break;
                    }
                }
                break;
            }
            case CMD_CRAM_Write:  {write_w(cram, vd.address, vd.data); break;}
            case CMD_VSRAM_Write: {write_w(vsram, vd.address, vd.data); break;}
            case CMD_VRAM_Write_and_DMA:  {dma_vdp_mem = VRAM; start_dma(bus, vbus,  vd.address, CMD_VRAM_Write);break;}
            case CMD_CRAM_Write_and_DMA:  {dma_vdp_mem = CRAM; start_dma(bus, vbus, vd.address, CMD_CRAM_Write); break;}
            case CMD_VSRAM_Write_and_DMA: {dma_vdp_mem = VSRAM; start_dma(bus, vbus, vd.address, CMD_VSRAM_Write); break;}
            case CMD_VRAM_Copy_and_DMA:   {dma_vdp_mem = VRAM; start_dma(bus, vbus, vd.address, CMD_VRAM_Write); break;}
        }
    }


    inline void handle_r_ram_access(BUS& bus, VBUS& vbus){
        switch (bus.vdp_code) {
            case CMD_VRAM_Read:   {
                switch (vram_req) {
                    case VRAM_Unused: {
                        vbus.r_req(bus.vdp_address);
                        vram_req = VRAM_Wait_H;
                        break;
                    }
                    case VRAM_Wait_H: {
                        bus.vdp_r_buffer = ((unsigned short)vbus.value) << 8;
                        vbus.r_req(bus.vdp_address + 1);
                        vram_req = VRAM_Wait_L;
                        break;
                    }
                    case VRAM_Wait_L:{
                        bus.vdp_r_buffer |= vbus.value;
                        bus.vdp_r_buffer_ready = true;
                        vram_req = VRAM_Unused;
                        break;
                    }
                }
                break;
            }
            case CMD_VSRAM_Read:  {
                bus.vdp_r_buffer = read_w(vsram, bus.vdp_address);
                bus.vdp_r_buffer_ready = true;
                break;
            }
            case CMD_CRAM_Read:   {
                bus.vdp_r_buffer = read_w(cram, bus.vdp_address);
                bus.vdp_r_buffer_ready = true;
                break;
            }
        }
    }

    inline void reset(){
        vram_write_in_progress = false;
        dma_in_progress = false;
        vram_copy_read = false;
        dma_index = 0;
        m68k_to_fetch = false;
        fill_first_written_h = false;
        fill_first_written_l = false;
        vdp_data_fetched = false;
        vram_copy_read = false;
        mem_access_i = 0;
        px = 0;
        py = 0;
        scanline_tick = 0;
        ticks_count = 0;
        pixel_i = 0;
        is_hblank = false;
        is_vblank = false;
        is_sprite_collision = false;
        is_sprite_overflow = false;
        is_vint_pending = false;
        x_pos = 0;
        vcounter = 0;
    }

    // TODO:  Programming VDP registers, Accessing VDP RAM
};

#endif