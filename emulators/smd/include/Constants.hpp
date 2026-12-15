#ifndef SMD_CONSTANTS_HPP
#define SMD_CONSTANTS_HPP
#include <iostream>
#define DEBUG_MODE 1

#if !DEBUG_MODE
#define S_MODE static inline
#else
#define S_MODE
#endif

namespace constants {
    constexpr size_t MC68K_CPU_CYCLE = 7'670'000;
    constexpr size_t Z80_CPU_CYCLE = 3'580'000;
    constexpr unsigned BYTE_SIGN_BIT = 0x80;
    constexpr unsigned BYTE_MASK = 0xff;
    constexpr unsigned WORD_SIGN_BIT = 0x8000;
    constexpr unsigned WORD_MASK = 0xffff;
    constexpr unsigned LONG_SIGN_BIT = 0x80000000;
    constexpr unsigned LONG_MASK = 0xffffffff;
    constexpr unsigned short SREG_MASK = 0xa71f;
};
#endif