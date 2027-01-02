#ifndef SMD_BUS_HPP
#define SMD_BUS_HPP
#include <cassert>
#include <vector>
#include "Simple.hpp"
#include "Constants.hpp"

struct VBUS{
    static inline unsigned char vram[1 << 16]{};
    unsigned char w_cycle = 0;
    bool w_running = false;
    bool r_running = false;
    unsigned short address = 0;
    unsigned char value = 0;

    inline void reset(){
        w_running = false;
        r_running = false;
        w_cycle = 0;
    }

    inline void w_req(unsigned short a, unsigned char v){
        address = a;
        value = v;
        w_cycle = 2; // 2 pixel clock
        w_running = true;
    }

    inline void r_req(unsigned short a){
        address = a;
        w_cycle = 2; // 2 pixel clock
        r_running = true;
    }
    inline void tick(){
        if (w_running){
            --w_cycle;
            if (!w_cycle){
                vram[address] = value;
                w_running = false;
            }
        } else if (r_running){
            --w_cycle;
            if (!w_cycle){
                value = vram[address];
                r_running = false;
            }
        }
    }
};

struct BUS {
    unsigned short vdp_word{};
    unsigned char result{};
    unsigned short vdp_h_counter{};
    unsigned short vdp_v_counter{};

    unsigned char ipl{};

    struct VDPData{
        unsigned short data{};
        unsigned short address{};
        unsigned char code{};
    };

    unsigned short vdp_address{};
    unsigned char vdp_code{};
    bool read_vdp_addr = false;

    bool read_vdp_status_reg = false;
    bool read_vdp_mem = false;

    bool dma_bus_request = false;

    VDPData next_to_w_buffer{};
    bool vdp_w_in_progress = false;

    SimpleDequeT<VDPData, 4> vdp_w_buffer{};
    unsigned short vdp_r_buffer{};
    bool vdp_r_buffer_ready = false;

    unsigned char vram_regs[24]{};
    unsigned short vram_status_reg{};

    inline void reset(){
        vdp_r_buffer_ready = false;
        dma_bus_request = false;
        vdp_w_in_progress = false;
        vdp_w_buffer.clear();
        dtack = true;
        dtack = false;
        dma_req = false;
        r_in_progress = false;
        w_in_progress = false;
    }

    inline void update_vdp_registers(unsigned short val){
        auto index = (val >> 8) & 0x1f;
        vram_regs[index] = (val & 0xff);
    }

    inline void vdp_write(VDPData vwd){
        if (vdp_w_buffer.size() != 4)
            vdp_w_buffer.push_back(vwd);
        else {
            next_to_w_buffer = vwd;
            vdp_w_in_progress = true;
            w_in_progress = true;
            dtack = true;
        }
    }

#if DEBUG_MODE
    std::vector<unsigned char> m68kmem;
#else
    static inline unsigned char m68kmem[1 << 24]{};
#endif
    S_MODE unsigned char z80mem[1 << 16]{};
    enum MemSrc{M68Km, Z80m} memsrc = M68Km;
    enum Mode {UDS,LDS,UDS_LDS} mode = UDS_LDS;
    unsigned address{};
    unsigned short m68k_data{};
    unsigned char  z80_data{};
    unsigned char tick_count{};
    bool dtack = false;
    VDPData dma_vdp_data{};
    bool dma_req = false;
    BUS(){
#if DEBUG_MODE
        m68kmem.resize(1 << 24);
#endif
    }
    bool r_in_progress = false;
    bool w_in_progress = false;

    inline void m68k_r_req(unsigned addr, Mode m){
        address = addr & 0x00ffffff;
// TODO
        if (addr == constants::VDP_CONTROL_PORT) {
            read_vdp_status_reg = true;
            tick_count = 4;
            return;
        } else if (addr == constants::VDP_DATA_PORT){
            tick_count = 4;
            read_vdp_mem = true;
            vdp_r_buffer_ready = false;
        }
        tick_count = 4;
        r_in_progress = true;
        memsrc = M68Km;
        mode = m;
    }

    inline void vdp_m68k_read_req(unsigned addr, VDPData vdpd){
        address = addr & 0x00ffffff;
        tick_count = 2;
        r_in_progress = true;
        memsrc = M68Km;
        mode = UDS_LDS;
        dma_vdp_data = vdpd;
        dma_req = true;
    }

    inline void m68k_w_req(unsigned addr, unsigned short data, Mode m){
#if DEBUG_MODE
        assert(!(address & 1));
#endif
        if (addr == constants::VDP_CONTROL_PORT) {
            if ((data >> 14) == 0x2) {
                update_vdp_registers(data);
                return;
            }
            if (!read_vdp_addr){
                if (data)
                    data += 0;
                vdp_address = data & 0x3fff;
                vdp_code = (data >> 14) & 0x3;
                read_vdp_addr = true;
                return;
            } else {
                vdp_address |= ((data & 0x3) << 14);
                vdp_code |= (((data >> 4) & 0xf) << 2);
                read_vdp_addr = false;
                return;
            }
            // TODO: 0x344/0x352 debug
        } else if (addr == constants::VDP_CONTROL_PORT + 2){
            // TODO: check
            vdp_address |= ((data & 0x3) << 14);
            vdp_code |= (((data >> 4) & 0xf) << 2);
            read_vdp_addr = false;
        } else if (addr == constants::VDP_DATA_PORT){
            vdp_write({data, vdp_address, vdp_code});
            vdp_address += vram_regs[0xf]; // auto inc
            return;
        }
        address = addr & 0x00ffffff;
        m68k_data = data;
        memsrc = M68Km;
        tick_count = 4;
        w_in_progress = true;
        mode = m;
    }

    inline void try_to_push_w_buffer(){
        if (vdp_w_in_progress && vdp_w_buffer.size() < 4){
            vdp_w_buffer.push_back(next_to_w_buffer);
            dtack = false;
            w_in_progress = false;
            vdp_w_in_progress = false;
        }
    }

    inline void tick(){
// TODO: dtack
        if (tick_count){
            --tick_count;
            // TODO: DTACK logic
            if (dtack) {try_to_push_w_buffer(); if (dtack) return;}
            if (!tick_count) {
                if (dtack) try_to_push_w_buffer();
                if (read_vdp_status_reg){
                    read_vdp_status_reg = false;
                    m68k_data = vram_status_reg;
                    return;
                } else if (read_vdp_mem && vdp_r_buffer_ready){
                    read_vdp_mem = false;
                    vdp_r_buffer_ready = false;
                    m68k_data = vdp_r_buffer;
                    return;
                }
                if (memsrc == M68Km) {
                    if (r_in_progress) {
                        switch(mode) {
                            case UDS: {m68k_data &= 0xff;   m68k_data |= (m68kmem[address] << 8); break;}
                            case LDS: {m68k_data &= 0xff00; m68k_data |= m68kmem[address + 1]; break;}
                            case UDS_LDS: {
                                m68k_data = (m68kmem[address] << 8) | m68kmem[address + 1];
                                if (dma_req){
                                    auto d = dma_vdp_data;
                                    d.data = m68k_data;
                                    vdp_w_buffer.push_back(d);
                                    dma_req = false;
                                }
                                break;
                            }
                        }
                        r_in_progress = false;
                    } else if (w_in_progress) {
                        switch(mode) {
                            case UDS: {m68kmem[address] = (unsigned char)((m68k_data >> 8) & 0xff); break;}
                            case LDS: {m68kmem[address + 1] = (unsigned char)((m68k_data) & 0xff); break;}
                            case UDS_LDS:{
                                m68kmem[address] = (unsigned char)((m68k_data >> 8) & 0xff);
                                m68kmem[address + 1] = (unsigned char)((m68k_data) & 0xff);
                                break;
                            }
                        }
                        w_in_progress = false;
                    }
                }
            }
        }
        if (dtack) try_to_push_w_buffer();
    }
    inline unsigned short m68k_get() const {
        switch (mode) {
            case UDS: return (m68k_data >> 8) & 0xff;
            case LDS: return m68k_data & 0xff;
            default:
                return m68k_data;
        }
    }
};
#endif