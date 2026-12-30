#ifndef SMD_CONSTANTS_HPP
#define SMD_CONSTANTS_HPP
#include <iostream>
#define DEBUG_MODE 1
#define PRINT_HEX_(n, c) std::setw(c) << std::setfill('0') << std::hex << (int)n << std::dec
#define PRINT_HEX(n, c) std::cout << PRINT_HEX_(n,c);

#if !DEBUG_MODE
#define S_MODE static inline
#else
#define S_MODE
#endif

namespace constants {
    constexpr size_t H40_PIXEL_WIDTH = 320;
    constexpr size_t H40_PIXEL_HEIGHT = 224;
    constexpr size_t H32_PIXEL_WIDTH = 256;
    constexpr size_t H32_PIXEL_HEIGHT = 224;

    constexpr size_t MC68K_CPU_CYCLE = 7'670'000;
    constexpr size_t Z80_CPU_CYCLE = 3'580'000;
    constexpr unsigned BYTE_SIGN_BIT = 0x80;
    constexpr unsigned BYTE_MASK = 0xff;
    constexpr unsigned WORD_SIGN_BIT = 0x8000;
    constexpr unsigned WORD_MASK = 0xffff;
    constexpr unsigned LONG_SIGN_BIT = 0x80000000;
    constexpr unsigned LONG_MASK = 0xffffffff;
    constexpr unsigned short SREG_MASK = 0xa71f;
    constexpr unsigned CARTRIDGE_ROM_RAM_BEGIN = 0x0;
    constexpr unsigned CARTRIDGE_ROM_RAM_END= 0x3fffff;
    constexpr unsigned Z80_SPACE_BEGIN = 0xA00000;
    constexpr unsigned Z80_SPACE_END = 0xA0ffff;
    constexpr unsigned VERSION_REGISTER = 0xA10000;
    constexpr unsigned CONTROLLER_1_DATA = 0xA10002;
    constexpr unsigned CONTROLLER_2_DATA = 0xA10004;
    constexpr unsigned EXPANSION_PORT_DATA = 0xA10006;
    constexpr unsigned CONTROLLER_1_CONTROL = 0xA10008;
    constexpr unsigned CONTROLLER_2_CONTROL = 0xA1000A;
    constexpr unsigned EXPANSION_PORT_CONTROL = 0xA1000C;
    constexpr unsigned CONTROLLER_1_SERIAL_TRANSMIT = 0xA1000E;
    constexpr unsigned CONTROLLER_1_SERIAL_RECEIVE = 0xA10010;
    constexpr unsigned CONTROLLER_1_SERIAL_CONTROL = 0xA10012;
    constexpr unsigned CONTROLLER_2_SERIAL_TRANSMIT = 0xA10014;
    constexpr unsigned CONTROLLER_2_SERIAL_RECEIVE = 0xA10016;
    constexpr unsigned CONTROLLER_2_SERIAL_CONTROL = 0xA10018;
    constexpr unsigned EXPANSION_PORT_SERIAL_TRANSMIT = 0xA1001A;
    constexpr unsigned EXPANSION_PORT_SERIAL_RECEIVE = 0xA1001C;
    constexpr unsigned EXPANSION_PORT_SERIAL_CONTROL = 0xA1001E;
    constexpr unsigned MEMORY_MODE_REGISTER = 0xA11000;
    constexpr unsigned Z80_BUS_REQUEST = 0xA11100;
    constexpr unsigned Z80_RESET = 0xA11200;
    constexpr unsigned TIME_REGISTERS_BEGIN = 0xA13000;
    constexpr unsigned TIME_REGISTERS_END = 0xA130ff;
    constexpr unsigned SRAM_ACCESS_REGISTER = 0xA130f1;
    // TODO: check bank register

    constexpr unsigned VDP_DATA_PORT = 0xC00000;
    constexpr unsigned VDP_CONTROL_PORT = 0xC00004;
    constexpr unsigned VDP_HV_COUNTER = 0xC00008;
    constexpr unsigned PSG_OUTPUT = 0xC00011;
    constexpr unsigned DEBUG_REGISTER = 0xC0001C;
};
#endif