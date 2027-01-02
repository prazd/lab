#ifndef SEGAMEGADRIVE_SMD_H
#define SEGAMEGADRIVE_SMD_H
#include "VDP.hpp"
#include "Cartridge.hpp"
#include "CPU.hpp"
struct SMD {
    Cartridge cartridge;
    M68K m68k{};
    BUS bus{};
    VBUS vbus{};
    VDP vdp{};
    inline void reset(){
        auto data = cartridge.buffer.data();
        m68k.prefetch_q.clear();
        m68k.iops_q.clear();
        m68k.ssp = M68K::read_mem(M68K::LONG, data);
        m68k.pc = M68K::read_mem(M68K::LONG, data + 4);
        m68k.pc_read_to_prefetch_q(data);
        m68k.pc_read_to_prefetch_q(data);
        m68k.sreg = 0x2700;
        std::fill(std::begin(m68k.dregs), std::end(m68k.dregs), 0);
        std::fill(std::begin(m68k.aregs.regs), std::end(m68k.aregs.regs), 0);
        bus.reset();
        vbus.reset();
        vdp.reset();
    }
    inline SMD(std::string_view sv): cartridge(sv){
        auto data = cartridge.buffer.data();
        std::copy(cartridge.buffer.begin(), cartridge.buffer.end(), std::begin(bus.m68kmem));
        reset();
    }

    unsigned pc{};
    inline void print_instruction(){
        // TODO: debug
        auto instruction = M68K::read_mem(M68K::WORD, (cartridge.buffer.data() + pc));
        auto di = M68K::decode(instruction);
//        std::cout << std::hex << std::setfill('0') << std::setw(4) <<  instruction << '\n';
//        std::cout << std::bitset<16>(instruction).to_string() << '\n';
//        std::cout <<std::dec<< (int)di.i_sz<< std::hex << '\n';
        if (instruction && di.unknown){
            pc += 2;
            while(!M68K::read_mem(M68K::WORD, (cartridge.buffer.data() + pc)))
                pc += 2;
            return;
        }
        auto res = M68K::disassemble(di, pc, cartridge.buffer.data());
        std::cout << std::hex << std::uppercase << pc << ':' << std::uppercase << res.to_sv() << '\n';
        pc += di.i_sz;
    }
};

#endif //SEGAMEGADRIVE_SMD_H
