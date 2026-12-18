#include "CPU.hpp"
#include "BUS.hpp"
#include <algorithm>
#if DEBUG_MODE
#include <cassert>
#endif

void M68K::fill_bus_write_req(unsigned address, unsigned value, OperandSize sz) {
    auto even_addr = address & 0x00fffffe;
    if (sz == BYTE){
        auto val = (unsigned short)(value & 0xff);
        val = (val << 8) | val; // duplicate
        iops_q.push_back({.address = even_addr, .iop = BusWriteReq, .bus_data = val,.bus_mode = (address & 1) ? BUS::LDS : BUS::UDS});
        iops_q.push_back({.iop = BusWriteWait});
    } else if (sz == WORD) {
        if (is_bad_address(address, false, false)) return;
        iops_q.push_back({.address = even_addr, .iop = BusWriteReq, .bus_data = (unsigned short)(value & 0xffff), .bus_mode = BUS::UDS_LDS});
        iops_q.push_back({.iop = BusWriteWait});
    } else if (sz == LONG){
        if (is_bad_address(address, false, false)) return;
        iops_q.push_back({.address = even_addr, .iop = BusWriteReq, .bus_data = (unsigned short)((value >> 16) & 0xffff), .bus_mode = BUS::UDS_LDS});
        iops_q.push_back({.iop = BusWriteWait});
        iops_q.push_back({.address = even_addr + 2, .iop = BusWriteReq, .bus_data = (unsigned short)(value & 0xffff), .bus_mode = BUS::UDS_LDS});
        iops_q.push_back({.iop = BusWriteWait});
    }
}

void M68K::instant_bus_write_req(unsigned address, unsigned value, OperandSize sz, BUS& bus) {
    auto even_addr = address & 0xfffffffe;
    if (di.opsz == BYTE){
        auto val = (unsigned short)(dst_value & 0xff);
        val = (val << 8) | val; // duplicate
        bus.m68k_w_req(even_addr, val, (address & 1) ? BUS::LDS : BUS::UDS);
        iops_q.push_back({.iop = BusWriteWait});
    } else if (di.opsz == WORD) {
        if (is_bad_address(address, false, false)) return;
        bus.m68k_w_req(even_addr, (unsigned short)(dst_value & 0xffff),  BUS::UDS_LDS);
        iops_q.push_back({.iop = BusWriteWait});
    } else {
        if (is_bad_address(address, false, false)) return;
        bus.m68k_w_req(even_addr, (unsigned short) ((dst_value >> 16) & 0xffff), BUS::UDS_LDS);
        iops_q.push_back({.iop = BusWriteWait});
        iops_q.push_back(
                {.address = even_addr + 2, .iop = BusWriteReq, .bus_data = (unsigned short) (dst_value & 0xffff), .bus_mode = BUS::UDS_LDS});
        iops_q.push_back({.iop = BusWriteWait});
    }
}

void M68K::fill_bus_read_req(unsigned address, BusReadDest brd, OperandSize sz, unsigned char n) {
    auto even_addr = address & 0xfffffffe;
    switch (sz) {
        case BYTE: {
            iops_q.push_back({.address = even_addr, .iop = BusReadReq, .brd = brd, .bus_mode = ((address & 1) ? BUS::LDS : BUS::UDS)});
            iops_q.push_back({.iop = BusReadWait, .brd = brd, .opsz = sz, .n = n});
            break;
        }
        case WORD: {
            if (is_bad_address(address, true, brd == BRDPrefetchQ)) return;
            iops_q.push_back({.address = even_addr, .iop = BusReadReq, .brd = brd, .bus_mode = BUS::UDS_LDS});
            iops_q.push_back({.iop = BusReadWait, .brd = brd, .n = n, .opsz = sz});
            break;
        }
        case LONG: {
            if (is_bad_address(address, true, brd == BRDPrefetchQ)) return;
            iops_q.push_back({.address = even_addr, .iop = BusReadReq, .brd = brd, .bus_mode = BUS::UDS_LDS});
            iops_q.push_back({.iop = BusReadWait, .brd = brd, .n = n, .opsz = sz});
            iops_q.push_back({.address = even_addr + 2, .iop = BusReadReq, .brd = BusReadDest((int)brd + 1), .bus_mode = BUS::UDS_LDS});
            iops_q.push_back({.iop = BusReadWait, .brd = BusReadDest((int)brd + 1), .n = n, .opsz = sz});
            break;
        }
    }
}

void M68K::instant_bus_read_req(unsigned address, BusReadDest brd, OperandSize sz, BUS& bus, unsigned char n) {
    auto even_addr = address & 0xfffffffe;
    switch (sz) {
        case BYTE: {
            bus.m68k_r_req(even_addr,  ((address & 1) ? BUS::LDS : BUS::UDS));
            iops_q.push_front({.iop = BusReadWait, .brd = brd, .n = n});
            break;
        }
        case WORD: {
            if (is_bad_address(address, true, brd == BRDPrefetchQ)) return;
            bus.m68k_r_req(even_addr,  BUS::UDS_LDS);
            iops_q.push_front({.iop = BusReadWait, .brd = brd, .n = n});
            break;
        }
        case LONG: {
            if (is_bad_address(address, true, brd == BRDPrefetchQ)) return;
            bus.m68k_r_req(even_addr,   BUS::UDS_LDS);
            iops_q.push_front({.iop = BusReadWait, .brd = brd, .n = n});
            iops_q.push_front({.address = even_addr + 2, .iop = BusReadReq, .brd = BusReadDest((int)brd + 1), .bus_mode = BUS::UDS_LDS});
            iops_q.push_front({.iop = BusReadWait, .brd = BusReadDest((int)brd + 1), .n = n});
            break;
        }
    }
}


void M68K::fill_bus_read_req_front(unsigned address, BusReadDest brd, OperandSize sz, unsigned char n) {
    auto even_addr = address & 0xfffffffe;
    switch (sz) {
        case BYTE: {
            iops_q.push_front({.iop = BusReadWait, .brd = brd, .n = n});
            iops_q.push_front({.address = even_addr, .iop = BusReadReq, .brd = brd, .bus_mode = ((address & 1) ? BUS::LDS : BUS::UDS)});
            break;
        }
        case WORD: {
            if (is_bad_address(address, true, brd == BRDPrefetchQ)) return;
            iops_q.push_front({.iop = BusReadWait, .brd = brd, .n = n});
            iops_q.push_front({.address = even_addr, .iop = BusReadReq, .brd = brd, .bus_mode = BUS::UDS_LDS});
            break;
        }
        case LONG: {
            if (is_bad_address(address, true, brd == BRDPrefetchQ)) return;
            iops_q.push_front({.iop = BusReadWait, .brd = brd, .n = n});
            iops_q.push_front({.address = even_addr + 2, .iop = BusReadReq, .brd = BusReadDest((int)brd + 1), .bus_mode = BUS::UDS_LDS});
            iops_q.push_front({.iop = BusReadWait, .brd = brd, .n = n});
            iops_q.push_front({.iop = BusReadWait, .brd = BusReadDest((int)brd + 1), .n = n});
            break;
        }
    }
}

//https://github.com/larsbrinkhoff/M68K-microcode/blob/master/doc/Yacht.txt
unsigned char M68K::calc_exec_cycles(const DecodedInfo& di) {
    auto ea = to_address_mode(di.ea_src, true);
    switch (di.i) {
        //        #<data>,CCR     check
        case ADD:
        case SUB: {
            // TODO: check
            if (di.opmode && di.opsz == LONG)
                return (ea == DataRegisterDirectMode || ea == AddressRegisterDirectMode || ea == Immediate) ? 4 : 2;
            return 0;
        }

        case ADDA:
        case SUBA:{
            if (di.opmode)
                return (ea == DataRegisterDirectMode || ea == AddressRegisterDirectMode || ea == Immediate) ?  4 : 2; // 8 - (np) / 6 - (np)
            return 4;
        }

        case ADDX:
        case SUBX: {
            if (di.src_type == OT_DREG && di.dst_type == OT_DREG) {
                return di.opsz != LONG ? 0 : 4;
            }
            return 0;
        }

        case ADDQ:
        case SUBQ: {
            return di.opsz == LONG ? 4 : 0;
        }
        case SBCD:
        case ABCD: {
            return 2;
        }

        case AND:
        case OR:{
            if (di.opsz != LONG) return 0;
            return (ea == DataRegisterDirectMode || ea == Immediate) ? 4 : 2;
        }

        // TODO: check
        case EORItoSR:
        case EORItoCCR:
        case ANDItoSR:
        case ANDItoCCR:
        case ORItoSR:
        case ORItoCCR:
            return 8;

        case EORI:
        case ORI:
        case ANDI:
        case SUBI:
        case ADDI: {
            return 4;
        }

        case MOVEtoSR:
        case MOVEtoCCR: return 0;

        case NBCD: return 2;
        case Scc : return (di.opmode ? (ea == DataRegisterDirectMode ? 2 : 0) : 0);
        case CMPI: return (di.opsz == LONG &&  ea == DataRegisterDirectMode ? 2 : 0);

        case BCLR:
        case BCHG:
        case BSET: {
            if (di.opsz == BYTE) return di.opmode ? 4 : 0;
            return di.opmode ? (di.d1_b > 15 ? 4 : 2) : (dregs[di.d1_b] > 15 ? 4 : 2);
        }

        case BTST: {
            if (di.opmode) return di.opsz == BYTE ? 8 : 10;
            return (di.opsz == LONG || ea == Immediate) ? 6 : 4;
        }

        case MOVEA: {
            if (di.opsz == WORD) {
                switch (ea) {
                    case DataRegisterDirectMode:
                    case AddressRegisterDirectMode: return 4;
                    case AddressRegisterIndirectMode:
                    case AddressRegisterIndirectPostIncMode: return 8;
                    case AddressRegisterIndirectPreDecMode: return 10;
                    case AddressRegisterIndirectDisplacementMode: return 12;
                    case AddressRegisterIndirectIndexMode: return 14;
                    case AbsoluteShort: return 12;
                    case AbsoluteLong: return 16;
                    case Immediate: return 8;
                }
            }
            switch (ea) {
                case DataRegisterDirectMode:
                case AddressRegisterDirectMode: return 4;
                case AddressRegisterIndirectMode:
                case AddressRegisterIndirectPostIncMode: return 12;
                case AddressRegisterIndirectPreDecMode: return 14;
                case AddressRegisterIndirectDisplacementMode: return 16;
                case AddressRegisterIndirectIndexMode: return 18;
                case AbsoluteShort: return 16;
                case AbsoluteLong: return 20;
                case Immediate: return 12;
            }
        }

        case CLR:
        case NEGX:
        case NEG:
        case NOT: {
            // TODO: check
            if (di.opsz == LONG)
                return ea == DataRegisterDirectMode ? 2 : 4;
            return 0;
        }
        case CMP:  return di.opsz == LONG ? 2 : 0;
        case CMPA: return 2;
        // TODO: check
        case CMPM: return 0;
        case EOR: return (di.opsz == LONG && ea == DataRegisterDirectMode ? 4 : 0);
        case PEA:
        case MOVEM: return 0;

        case ASL:
        case ASR:
        case LSL:
        case LSR:
        case ROL:
        case ROR:
        case ROXL:
        case ROXR: {
            if (di.dst_type != OT_EA) {
                auto shift = di.opmode ? dregs[di.r_src] & 0x3f : (!di.r_src ? 8 : di.r_src);
                if (di.opsz == LONG)
                    return 4 + (2 * shift);
                return 2 + (2 * shift);
            }
            return 0;
        }

        case EXG: return 2;

        case Bcc: {
            return (is_cond((ConditionCode)di.d1_b) ? 2 : 4); // TODO: check
        }
        case MOVEQ: return 0;
        case NOP:   return 0;


        case BRA: return 2;
        case BSR: return 2;

        case CHK: {
            return 6; // TODO: check trap
        }
        case DBcc: {
            if (!is_cond((ConditionCode)di.d1_b)){
                return 2;
            }
            // TODO: finish
        }

        case MULU: {
            return 38 + (2 * popcount(operand_a_l));
        }
        case MULS: {
            auto x = operand_a_l << 1;
            size_t m = 0;
            for (int i = 0; i < 16; ++i){
                bool c =  x & (1 << i);
                bool nc = x & (1 << (i + 1));
                m += (c ^ nc);
            }
            return 38 + (2 * m);
        }

        case STOP: return 2;
        case MOVEUSP: return 0;
        case TAS: return 2;

        case EXT:
        case RTE:
        case MOVEP: // TODO: check
        case RTS:
        case RTR:
        case LINK:
        case UNLK:
        case TST:
        case SWAP:
        case MOVE: // TODO: check
            return 0;

        case LEA: return (ea == AddressRegisterIndirectIndexMode ? 4 : 0); // TODO: check

        case ILLEGAL:
        case TRAP: return 6;

        case MOVEfromSR: return  (ea == DataRegisterDirectMode ? 2 : 0);

        case JSR: // TODO: check
        case JMP: {
            if (ea == AbsoluteShort || ea == AddressRegisterIndirectDisplacementMode) return 2;
            if (ea == AddressRegisterIndirectIndexMode) return 6;
            return 0;
        }


// TODO: finish
        case TRAPV: return 2;
        //https://github.com/larsbrinkhoff/m68k-microcode/blob/master/doc/Yacht.txt#L893C10-L895C20
        case RESET: return 128; // 124 + 4
        case DIVS: {
            unsigned a = dregs[di.r_dst];
            unsigned b = operand_a_l & 0xffff;
            bool a_s = a & 0x80'00'00'00;
            bool b_s = b & 0x80'00;
            if (!b) return 38; // Division by zero
            size_t t = 0;
            if (b_s) {b = (unsigned)(-((short)b)); t += 2;}
            if (a_s) {a = -a;}
            if ((a >> 16) >= b) return (a_s ? 18 : 16);

            auto res = a/b;
            if (!a_s && b_s) {t += (res ? 16 : 0);}
            if (a_s) {t += 16;}

            if (((a_s == b_s) && res > 0x7fff) ||
                ((a_s != b_s) && res > 0x8000)
            ) t += 4;
            return 120 + t;
        }
        case DIVU: {
            auto a = dregs[di.r_dst];
            auto b = operand_a_l & 0xffff;
            if (!b) return 38; // Division by zero
            if ((a >> 16) >= b) return 10;
            b <<= 16;
            size_t t = 0;
            for (size_t i = 0; i < 15; ++i){
                auto v = a & 0x80'00'00'00;
                a <<= 1;
                t += (v) ? (a-=b, 0) : (a >= b ? (a-=b, 2) : 4);
            }
            return t + 76;
        }

    }
}


void M68K::fill_ea(const DecodedInfo& di, bool is_src){
    auto mode = (is_src ? di.ea_mode_src : di.ea_mode_dst);
    switch (mode) {
        case AddressRegisterIndirectMode:{
            iops_q.push_back({.iop = (is_src ?
                                      (di.ea_addr_src ? CalcEA_AREG_IndirectSrc_Addr : CalcEA_AREG_IndirectSrc) :
                                      (di.ea_addr_dst ? CalcEA_AREG_IndirectDst_Addr : CalcEA_AREG_IndirectDst))});
            break;
        }
        case AddressRegisterIndirectPostIncMode:{
            iops_q.push_back({.iop = (is_src ?
                                      (di.ea_addr_src ? CalcEA_AREG_PostIncSrc_Addr : CalcEA_AREG_PostIncSrc) :
                                      (di.ea_addr_dst ? CalcEA_AREG_PostIncDst_Addr : CalcEA_AREG_PostIncDst))});
            break;
        }
        case AddressRegisterIndirectPreDecMode:{
            iops_q.push_back({.iop = (is_src ?
                                      (di.ea_addr_src ? CalcEA_AREG_PreDecSrc_Addr : CalcEA_AREG_PreDecSrc) :
                                      (di.ea_addr_dst ? CalcEA_AREG_PreDecDst_Addr : CalcEA_AREG_PreDecDst))});
            break;
        }
        case AddressRegisterIndirectDisplacementMode: {
            iops_q.push_back({.iop = InstNextPrefetch});
            iops_q.push_back({.iop = (is_src ?
                                      (di.ea_addr_src ? CalcEA_AREG_IndirectDispModeSrc_Addr : CalcEA_AREG_IndirectDispModeSrc) :
                                      (di.ea_addr_dst ? CalcEA_AREG_IndirectDispModeDst_Addr : CalcEA_AREG_IndirectDispModeDst))});
            break;
        }
        case AddressRegisterIndirectIndexMode: {
            iops_q.push_back({.iop = InstNextPrefetch});
            iops_q.push_back({.iop = (is_src ?
                                      (di.ea_addr_src ? CalcEA_AREG_IndirectIndexModeSrc_Addr : CalcEA_AREG_IndirectIndexModeSrc) :
                                      (di.ea_addr_dst ? CalcEA_AREG_IndirectIndexModeDst_Addr : CalcEA_AREG_IndirectIndexModeDst))});
            break;
        }
        case ProgramCounterIndirectDisplacementMode: {
            iops_q.push_back({.iop = (is_src ?
                                      (di.ea_addr_src ? CalcEA_PC_IndirectDispModeSrc_Addr : CalcEA_PC_IndirectDispModeSrc) :
                                      (di.ea_addr_dst ? CalcEA_PC_IndirectDispModeDst_Addr : CalcEA_PC_IndirectDispModeDst))});
            break;
        }

        case ProgramCounterIndirectIndexMode: {
            iops_q.push_back({.iop = (is_src ?
                                      (di.ea_addr_src ? CalcEA_PC_IndirectIndexModeSrc_Addr : CalcEA_PC_IndirectIndexModeSrc) :
                                      (di.ea_addr_dst ? CalcEA_PC_IndirectIndexModeDst_Addr : CalcEA_PC_IndirectIndexModeDst))});
            break;
        }

        case AbsoluteShort: {
            iops_q.push_back({.iop = InstNextPrefetch});
            iops_q.push_back({.iop = (is_src ?
                                      (di.ea_addr_src ? CalcEA_AbsoluteShortSrc_Addr : CalcEA_AbsoluteShortSrc) :
                                      (di.ea_addr_dst ? CalcEA_AbsoluteShortDst_Addr : CalcEA_AbsoluteShortDst))});
            break;
        }
        case AbsoluteLong: {
            iops_q.push_back({.iop = InstNextPrefetch});
            iops_q.push_back({.iop = (is_src ?
                                      (di.ea_addr_src ? CalcEA_AbsoluteLongSrc_Addr : CalcEA_AbsoluteLongSrc) :
                                      (di.ea_addr_dst ? CalcEA_AbsoluteLongDst_Addr : CalcEA_AbsoluteLongDst))});
            break;
        }
        case Immediate: {
            iops_q.push_back({.iop = InstNextPrefetch});
            iops_q.push_back({.iop = (is_src ?
                                      (di.ea_addr_src ? CalcEA_ImmediateSrc_Addr : CalcEA_ImmediateSrc) :
                                      (di.ea_addr_dst ? CalcEA_ImmediateDst_Addr : CalcEA_ImmediateDst))});
            break;
        }

    }
}

void M68K::inst_next_prefetch(BUS& bus) {
    instant_bus_read_req(pc, BRDPrefetchQ, WORD, bus);
}

void M68K::inst_exec_check(BUS& bus) {
    if (!exception && !iops_q.empty() && iops_q.front().iop == Execute && di.ready_src && di.ready_dst){
        iops_q.pop_front();
        exec(di, bus);
        if (!di.sreg_only && di.dst_type == OT_EA &&
            (di.ea_mode_dst != AddressRegisterDirectMode || di.ea_mode_dst != DataRegisterDirectMode)){
            instant_bus_write_req( dst_addr, dst_value, di.opsz, bus);
            fill_prefetch_after_exec<true>(di);
        } else {
            fill_prefetch_after_exec<false>(di);
        }
    }
}

void M68K::handle_ea(InternalOp iop, M68K::DecodedInfo& di, BUS& bus) {
    bool is_src = (iop == CalcEA_AREG_IndirectSrc || iop == CalcEA_AREG_IndirectSrc_Addr ||
                   iop == CalcEA_AREG_PostIncSrc  || iop == CalcEA_AREG_PostIncSrc_Addr  ||
                   iop == CalcEA_AREG_PreDecSrc   || iop == CalcEA_AREG_PreDecSrc_Addr   ||
                   iop == CalcEA_AREG_IndirectDispModeSrc    || iop == CalcEA_AREG_IndirectDispModeSrc_Addr ||
                   iop == CalcEA_AREG_IndirectIndexModeSrc   || iop == CalcEA_AREG_IndirectIndexModeSrc_Addr ||
                   iop == CalcEA_PC_IndirectDispModeSrc      || iop == CalcEA_PC_IndirectDispModeSrc_Addr ||
                   iop == CalcEA_PC_IndirectIndexModeSrc   || iop == CalcEA_PC_IndirectIndexModeSrc_Addr ||
                   iop == CalcEA_AbsoluteShortSrc   || iop == CalcEA_AbsoluteShortSrc_Addr ||
                   iop == CalcEA_AbsoluteLongSrc   || iop == CalcEA_AbsoluteLongSrc_Addr ||
                   iop == CalcEA_ImmediateSrc   || iop == CalcEA_ImmediateSrc_Addr
                );
    bool is_addr = (is_src ? di.ea_addr_src : di.ea_addr_dst);
    auto& addr =  (is_src ? src_addr : dst_addr);
    auto& ready = (is_src ? di.ready_src : di.ready_dst);
    auto& op    = (is_src ? operand_a_l : operand_b_l);
    auto reg    = (is_src ? di.ea_reg_src : di.ea_reg_dst);
    auto brd_op =  (is_src ? BRDOperandA1 : BRDOperandB1);
    bool prefetch_after_ea = false;
    bool calc_skip = (is_src ? di.ea_src_calc_skip : di.ea_dst_calc_skip);

    if (iop <= CalcEA_AREG_IndirectDst_Addr) {
        addr = aregs[reg];
        if (!is_addr) instant_bus_read_req(addr, brd_op, di.opsz, bus);
        else op = addr;
        ready = true;
    } else if (iop >= CalcEA_AREG_PostIncSrc && iop <= CalcEA_AREG_PostIncDst_Addr){
        addr = aregs[reg];
        if (!is_addr) instant_bus_read_req(addr, brd_op, di.opsz, bus);
        else op = addr;
        // TODO: check
        if(!((exception && !is_src) && di.i != CMPI)) aregs[reg] += (reg == 7 ? di.opsz != LONG ? 2 : 4 : di.opsz);
        ready = true;
    } else if (iop >= CalcEA_AREG_PreDecSrc && iop <= CalcEA_AREG_PreDecDst_Addr) {
        addr = aregs[reg] -= (reg == 7 ? (di.opsz != LONG ? 2 : 4) : di.opsz);
        if (!calc_skip) iops_q.push_front({.iop = INOP});
        if (!is_addr) instant_bus_read_req(addr, brd_op, di.opsz, bus);
        else op = addr;
        ready = true;
    } else if (iop >= CalcEA_AREG_IndirectDispModeSrc && iop <= CalcEA_AREG_IndirectDispModeDst_Addr) {
        addr = aregs[reg] + sign_extend_to_l(read_prefetch_q());
        if (!is_addr) instant_bus_read_req(addr, brd_op, di.opsz, bus);
        else op = addr;
        di.ready_src = true;
    } else if (iop >= CalcEA_AREG_IndirectIndexModeSrc && iop <= CalcEA_AREG_IndirectIndexModeDst_Addr) {
        addr = aregs[reg] + calc_xn();
        if (!calc_skip) iops_q.push_front({.iop = INOP}); // calc time
        if (!is_addr) instant_bus_read_req(addr, brd_op, di.opsz, bus);
        else op = addr;
        di.ready_src = true;
    } else if (iop >= CalcEA_PC_IndirectDispModeSrc && iop <= CalcEA_PC_IndirectDispModeDst_Addr) {
        addr = (d_offset) + sign_extend_to_l(read_prefetch_q());
        fill_prefetch_req_front();
        if (!is_addr) instant_bus_read_req(addr, brd_op, di.opsz, bus);
        else op = addr;
        di.ready_src = true;
    } else if (iop >= CalcEA_PC_IndirectIndexModeSrc && iop <= CalcEA_PC_IndirectIndexModeDst_Addr) {
        addr = (d_offset) + calc_xn();
        if (!calc_skip) iops_q.push_front({.iop = INOP}); // calc time
        fill_prefetch_req_front();
        if (!is_addr) instant_bus_read_req(addr, brd_op, di.opsz, bus);
        else op = addr;
        di.ready_src = true;
    } else if (iop >= CalcEA_AbsoluteShortSrc && iop <= CalcEA_AbsoluteShortDst_Addr){
        addr = sign_extend_to_l(read_prefetch_q());
        if (!is_addr) instant_bus_read_req(addr, brd_op, di.opsz, bus);
        else op = addr;
        di.ready_dst = true;
    } else if (iop >= CalcEA_AbsoluteLongSrc && iop <= CalcEA_AbsoluteLongDst_Addr) {
        addr = (((unsigned)read_prefetch_q()) << 16) | read_prefetch_q();
        fill_prefetch_req_front(); // TODO: check
        if (!is_addr) instant_bus_read_req(addr, brd_op, di.opsz, bus);
        else op = addr;
        di.ready_dst = true;
    } else if (iop >= CalcEA_ImmediateSrc && iop <= CalcEA_ImmediateDst_Addr) {
        op = read_prefetch_q();
        if (di.opsz == LONG){
            op = (op << 16) | read_prefetch_q();
            fill_prefetch_req_front();
        }
        ready = true;
    }
//    if (di.i == JSR) pc = src_addr; // TODO: check
//    if (prefetch_after_ea &&
//    !(iop >= CalcEA_AbsoluteLongSrc && iop <= CalcEA_AbsoluteLongDst_Addr))
//        fill_prefetch_req_front();
}

void M68K::tick(BUS& bus){
//    TODO:
//    calc src EA addr only (src/dst) + https://pasti.fxatari.com/68kdocs/68kPrefetch.html (prefetch tables)
    if (iops_q.empty()) {
        instruction_finish = false;
#if DEBUG_MODE
        assert(prefetch_q.size() == 2);
#endif
        opcode_pc = pc - 4;
        opcode = read_prefetch_q();
        di = decode(opcode);
        d_offset = opcode_pc + (di.d16offset ? di.d16offset : 2);
        opsz = di.opsz;
        update_mask_n_sign_bit();

        if ((di.dst_type == OT_LIST || di.src_type == OT_LIST) && di.read_imm) read_displacement();
        // TODO: OT_EMPTY handle
        // SRC
        if (di.src_type == OT_EA) {
             if (di.ea_mode_src == DataRegisterDirectMode) {
                operand_a_l = dregs[di.ea_reg_src] & di.mask; di.ready_src = true;
            } else if (di.ea_mode_src == AddressRegisterDirectMode) {
                operand_a_l = aregs[di.ea_reg_src] & di.mask; di.ready_src = true;
            } else {
//                 fill_prefetch_before_ea_calc(di.ea_mode_src, di.opsz);
                 fill_ea(di,true);
             }
        } else if (di.src_type == OT_IMM) {
            if (di.read_imm) read_displacement();
            else if (di.read_displacement_by_value) read_displacement_by_value();
//            if (di.read_prefetch) di.prefetched = read_prefetch_q(); // TODO: check
        } else if (di.src_type == OT_DREG){
            operand_a_l = dregs[di.r_src] & di.mask;
            di.ready_src = true;
        } else if (di.src_type == OT_AREG){
            operand_a_l = aregs[di.r_src] & di.mask; di.ready_src = true;
        }
//        else if (di.read_predec_args)  fill_predec_args();
//        else if (di.read_postinc_args) fill_post_inc_args();

        // DST
        if (di.dst_type == OT_EA) {
            if (di.ea_mode_dst == DataRegisterDirectMode) {
                operand_b_l = dregs[di.ea_reg_dst] & di.mask;
                di.ready_dst = true;
            } else if (di.ea_mode_dst == AddressRegisterDirectMode) {
                operand_b_l = aregs[di.ea_reg_dst] & di.mask;
                di.ready_dst = true;
            }
            else {
//                fill_prefetch_before_ea_calc(di.ea_mode_dst, di.opsz);
                fill_ea(di,false);
            }
        } else if (di.dst_type == OT_DREG){
            operand_b_l = dregs[di.r_dst] & di.mask;
            di.ready_dst = true;
        } else if (di.dst_type == OT_AREG){
            operand_b_l = aregs[di.r_dst] & di.mask;
            di.ready_dst = true;
        } else if (di.dst_type == OT_LABEL){
            if (di.read_imm) read_displacement();
        }
        fill_prefetch_before_exec(di);
        // EXEC
        if (exec_cycles = calc_exec_cycles(di); exec_cycles)
            iop_push_nops(exec_cycles-1);
        iops_q.push_back({.iop = Execute});
    }

    auto iopv = iops_q.front();
    switch(iopv.iop){
        case InstNextPrefetch: {
            iops_q.pop_front();
            inst_next_prefetch(bus);
            break;
        }
        case BusReadReq: {
            if (is_bad_address(iopv.address, true, true)){ // TODO: check
                iops_q.pop_front();
                break;
            }
            bus.m68k_r_req(iopv.address, iopv.bus_mode);
            iops_q.pop_front();
            break;
        }
        case BusReadWait: {
            if (!bus.r_in_progress) {
                switch(iopv.brd) {
                    case BRDOperandA1: operand_a_w1 = bus.m68k_get() & di.mask; operands_a_to_long(); break;
                    case BRDOperandA2: operand_a_w2 = bus.m68k_get() & di.mask; operands_a_to_long(); break;
                    case BRDOperandB1: operand_b_w1 = bus.m68k_get() & di.mask; operands_b_to_long(); break;
                    case BRDOperandB2: operand_b_w2 = bus.m68k_get() & di.mask; operands_b_to_long(); break;
                    case BRDPrefetchQ: {
                        prefetch_q.push_back(bus.m68k_data);
                        pc+=2;
                        if (di.read_dl_h){
                            di.d_l <<= 16;
                            di.d_l |= read_prefetch_q();
                            di.read_dl_h = false;
                        }
                        break;}
                    case BRDDataRegisterL_SE:{
                        switch (iopv.opsz) {
                            case BYTE: dregs[iopv.n] = sign_extend_to_l((unsigned char)(bus.m68k_get() & 0xff)); break;
                            case WORD: dregs[iopv.n] = sign_extend_to_l(bus.m68k_get()); break;
                            case LONG: dregs[iopv.n] &= 0xffff0000; dregs[iopv.n] |= bus.m68k_get(); break;
                        }
                        break;
                    }
                    case BRDAddressRegisterH: {
                        if (di.i == MOVEM && di.ea_mode_src == AddressRegisterIndirectPostIncMode && di.ea_reg_src == iopv.n) break;
                        aregs[iopv.n] &= 0xffff; aregs[iopv.n] |= (((unsigned)bus.m68k_get()) << 16);
                        break;
                    }
                    case BRDAddressRegisterL: {
                        // TODO: maybe after all iops
                        if (di.i == MOVEM && di.ea_mode_src == AddressRegisterIndirectPostIncMode && di.ea_reg_src == iopv.n){
                            aregs[iopv.n] = src_addr + (popcount(di.d_l) * di.opsz);
                            break;
                        }
                        aregs[iopv.n] &= 0xffff0000; aregs[iopv.n] |= (bus.m68k_get());
                        break;
                    }

                    case BRDDataRegisterH: {
                        dregs[iopv.n] &= 0xffff; dregs[iopv.n] |= (((unsigned)bus.m68k_get()) << 16);
                        break;
                    }
                    case BRDDataRegisterL: {
                        dregs[iopv.n] &= 0xffff0000; dregs[iopv.n] |= (bus.m68k_get());
                        break;
                    }

                    case BRDAddressRegisterL_SE: {
                        switch (iopv.opsz) {
                            // TODO: check
                            case BYTE: aregs[iopv.n] = sign_extend_to_l((unsigned char)(bus.m68k_get() & 0xff)); break;
                            case WORD:{
                                if (di.i == MOVEM && di.ea_mode_src == AddressRegisterIndirectPostIncMode && di.ea_reg_src == iopv.n){
                                    aregs[iopv.n] = src_addr + (popcount(di.d_l) * 2);
                                    break;
                                }
                                aregs[iopv.n] = sign_extend_to_l(bus.m68k_get()); break;
                            }
                            default:
                                aregs[iopv.n] &= 0xffff0000; aregs[iopv.n] |= (bus.m68k_get() & 0xff); break;
                        }
                        break;
                    }
                    case BRDDataRegisterB0: {
                        dregs[iopv.n] &= 0xffffff00;
                        dregs[iopv.n] |= bus.m68k_get() & 0xff;
                        break;
                    }
                    case BRDDataRegisterB1: {
                        dregs[iopv.n] &= 0xffff00ff;
                        dregs[iopv.n] |= (bus.m68k_get() & 0xff) << 8;
                        break;
                    }
                    case BRDDataRegisterB2: {
                        dregs[iopv.n] &= 0xff00ffff;
                        dregs[iopv.n] |= (bus.m68k_get() & 0xff)<<16;
                        break;
                    }
                    case BRDDataRegisterB3: {
                        dregs[iopv.n] &= 0xffffff;
                        dregs[iopv.n] |= ((bus.m68k_get() & 0xff)<<24);
                        break;
                    }

                    case BRDDataRegisterByteL: {
                        aregs[iopv.n] &= 0xff; aregs[iopv.n] |= ((bus.m68k_get() >> 8) & 0xff); // TODO: check
                        break;
                    }
                    case BRDDataRegisterByteH: {
                        aregs[iopv.n] &= 0xff00; aregs[iopv.n] |= ((bus.m68k_get() >> 8) & 0xff); // TODO: check
                        break;
                    }
                    case BRD_PC_H:{
                        pc &= 0xffff;
                        pc |= (bus.m68k_get() << 16);
                        break;
                    }
                    case BRD_PC_L:{
                        pc &= 0xffff0000;
                        pc |= bus.m68k_get();
                        break;
                    }

                    case BRD_SSP_H:{
                        ssp &= 0xffff;
                        ssp |= (bus.m68k_get() << 16);
                        break;
                    }

                    case BRD_SSP_L:{
                        ssp &= 0xffff0000;
                        ssp |= bus.m68k_get();
                        break;
                    }

                    case BRD_SREG:{
                        sreg = bus.m68k_get();
                        sreg &= constants::SREG_MASK;
                        break;
                    }
                    case BRD_SREG_USER:{
                        sreg &= 0xff00;
                        sreg |= bus.m68k_get() & 0xff;
                        sreg &= constants::SREG_MASK;
                        break;
                    }
                }
                iops_q.pop_front();
            }
            break;
        }
        case BusWriteReq: {
            bus.m68k_w_req(iopv.address, iopv.bus_data, iopv.bus_mode);
            iops_q.pop_front();
            break;
        }
        case BusWriteWait: {
            if (!bus.w_in_progress) {iops_q.pop_front();}
            break;
        }
        case INOP: {iops_q.pop_front(); break;}
        case Execute:{
            iops_q.pop_front();
            exec(di, bus);
            if (di.dst_type == OT_EA &&
               (!di.sreg_only && di.ea_mode_dst != AddressRegisterDirectMode && di.ea_mode_dst != DataRegisterDirectMode)){
                instant_bus_write_req( dst_addr, dst_value, di.opsz, bus);
                fill_prefetch_after_exec<true>(di);
            } else {
                if (di.i == RTS || di.i == RTR) fill_prefetch_after_exec<true>(di);
                else fill_prefetch_after_exec<false>(di);
            }
            break;
        }
        default: {
            if (!di.ready_src || !di.ready_dst)
                 handle_ea(iops_q.pop_front().iop, di, bus);
        }
    }

    inst_exec_check(bus);
    if (exception){
        exception = false;
        was_exception = true;
        iops_q.clear();
        prefetch_q.clear();
        fill_exception(exception_vector, opcode_pc);
    }
    if (iops_q.empty()){
        instruction_finish = true;
        handled_exception = false;
    }
}

// read opcode (prefetch queue)
// read dst src
// prefetch if need

M68K::AddressMode M68K::to_address_mode(unsigned char val, bool mr){
    unsigned char mode_field = mr ? (val >> 3) & 0x7 : val & 0x7;
    unsigned char reg_field = mr ? val & 0x7 : (val >> 3) & 0x7;
    if (mode_field == 0b000) return DataRegisterDirectMode;
    if (mode_field == 0b001) return AddressRegisterDirectMode;
    if (mode_field == 0b010) return AddressRegisterIndirectMode;
    if (mode_field == 0b011) return AddressRegisterIndirectPostIncMode;
    if (mode_field == 0b100) return AddressRegisterIndirectPreDecMode;
    if (mode_field == 0b101) return AddressRegisterIndirectDisplacementMode;
    if (mode_field == 0b110) return AddressRegisterIndirectIndexMode;
    if (mode_field == 0b111 && reg_field == 0b000) return AbsoluteShort;
    if (mode_field == 0b111 && reg_field == 0b001) return AbsoluteLong;
    if (mode_field == 0b111 && reg_field == 0b010) return ProgramCounterIndirectDisplacementMode;
    if (mode_field == 0b111 && reg_field == 0b011) return ProgramCounterIndirectIndexMode;
    if (mode_field == 0b111 && reg_field == 0b100) return Immediate;
    return Unknown;
}

bool M68K::is_cond(M68K::ConditionCode cc) {
    switch (cc) {
        case CC_BRA: return true;
        case CC_BSR: return false;
        case CC_CC: return !get_sreg(Carry);
        case CC_CS: return get_sreg(Carry);
        case CC_VS: return get_sreg(Overflow);
        case CC_VC: return !get_sreg(Overflow);
        case CC_EQ: return get_sreg(Zero);
        case CC_NE: return !get_sreg(Zero);
        case CC_GE: return get_sreg(Negative) == get_sreg(Overflow);
        case CC_GT: return !get_sreg(Zero) && get_sreg(Negative) == get_sreg(Overflow);
        case CC_LE: return get_sreg(Zero) || get_sreg(Negative) != get_sreg(Overflow);
        case CC_LT: return get_sreg(Negative) != get_sreg(Overflow);
        case CC_HI: return !get_sreg(Carry) && !get_sreg(Zero);
        case CC_LS: return get_sreg(Carry) || get_sreg(Zero);
        case CC_MI: return get_sreg(Negative);
        case CC_PL: return !get_sreg(Negative);
    }
}

void M68K::fill_prefetch_before_ea_calc(AddressMode am, OperandSize opsz) {
    if (am == AbsoluteLong || (am == Immediate && opsz == LONG))
        fill_prefetch_req_back();
}

void M68K::fill_prefetch_before_exec(const DecodedInfo& di) {
    // todo: finish
    switch (di.i) {
        case SBCD:
        case ABCD:
        case EORI:
        case ORI:
        case ANDI:
        case SUBI:
        case ADDI:
        case CMPI:
        case BCHG:
        case BSET:
        case BCLR:
        case BTST:
        case CLR:
        case NEGX:
        case NEG:
        case NOT:
        case MOVEfromSR:
        case NBCD:
        case ADDQ:
        case SUBQ:
        case Scc:
        case AND:
        case OR:
        case EXG:
        case MULU:
        case MULS:
        case ADD:
        case SUB:
        case ADDA:
        case SUBA:
        case ADDX:
        case SUBX:
        case CMP:
        case CMPA:
        case EOR:
        case CHK:
        case ASL: case ASR:
        case LSL: case LSR:
        case ROL: case ROR:
        case ROXL: case ROXR:{
            iops_q.push_front({.iop = InstNextPrefetch}); break;
        }
        case MOVE: {
            if (di.ea_mode_dst == AddressRegisterIndirectPreDecMode)
                iops_q.push_back({.iop = InstNextPrefetch});
            break;
        }
        case MOVEM: {
            iops_q.push_back({.iop = InstNextPrefetch});
            break;
        }
        case PEA: { // TODO: check
            if (di.ea_mode_src != AbsoluteShort && di.ea_mode_src != AbsoluteLong)
                iops_q.push_back({.iop = InstNextPrefetch});
            break;
        }

    }
}


void M68K::exec(const DecodedInfo& di, BUS& bus) {
    // TODO: finish
    switch(di.i){
        case ABCD: {
            unsigned char a = di.opmode ? (operand_a_l & 0xff) : dregs[di.r_src] & 0xff;
            unsigned char b = di.opmode ? (operand_b_l & 0xff) : dregs[di.r_dst] & 0xff;
            unsigned r1 = a + b + get_sreg(Extend);
            unsigned low = (a & 0xf) + (b & 0xf) + get_sreg(Extend);
            unsigned char correction = 0;

            correction |= (low > 9) ? 0x6 : 0x0;
            correction |=  (r1 > 0x99) ? 0x60 : 0x0;

            unsigned res = (r1 + correction);

            set_sreg(Carry,  res > 0xff);
            set_sreg(Extend,  res > 0xff);
            set_sreg(Zero,      (res & 0xff) != 0 ? 0 : get_sreg(Zero));

            set_sreg(Overflow,    !(r1 & di.sign_bit) && (res & di.sign_bit));
            set_sreg(Negative, res & di.sign_bit);
            dst_value = res & di.mask;
            break;
        }
        case ADD:{
            unsigned long res = ((unsigned long)(operand_b_l & di.mask)) + ((unsigned long)(operand_a_l & di.mask));
            set_sreg(Extend, res > di.mask);
            set_sreg(Carry,  res > di.mask);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            set_sreg(Overflow, ((operand_b_l & di.sign_bit) == (operand_a_l & di.sign_bit)) && ((res & di.sign_bit) != (operand_a_l & di.sign_bit)));
            dst_value = res & di.mask;
            break;
        }
        case ADDA: {
            auto arg = di.opsz == WORD ? sign_extend_to_l((unsigned short)(operand_a_l & di.mask)) : operand_a_l;
            dst_value = (aregs[di.r_dst] + arg);
            break;
        }
        case ADDI: {
            unsigned long res = ((unsigned long)(operand_b_l & di.mask) + (di.d_l & di.mask));
            set_sreg(Extend, res > di.mask);
            set_sreg(Carry,  res > di.mask);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            set_sreg(Overflow, ((operand_b_l & di.sign_bit) == (di.d_l & di.sign_bit)) && ((res & di.sign_bit) != (di.d_l & di.sign_bit)));
            dst_value = res & di.mask;
            break;
        }
        case ADDQ: {
            unsigned long res = ((unsigned long)operand_b_l & di.mask) + (!di.d1_b ? 8 : di.d1_b);
            if (di.ea_mode_dst != AddressRegisterDirectMode){
                set_sreg(Extend, res > di.mask);
                set_sreg(Carry,  res > di.mask);
                set_sreg(Negative, res & di.sign_bit);
                set_sreg(Zero,      (res & di.mask) == 0);
                set_sreg(Overflow, (!(operand_b_l & di.sign_bit) && (res & di.sign_bit)));
            }
            dst_value = res & di.mask;
            break;
        }
        case ADDX: {
            // TODO: simplify
            unsigned long res_u = (unsigned long)((operand_b_l & di.mask)) + (unsigned long)((operand_a_l & di.mask)) + get_sreg(Extend);
            long res {};
            if (di.opsz == BYTE){
                res = (long)((char)(operand_b_l & di.mask)) + (long)((char)(operand_a_l & di.mask)) + get_sreg(Extend);
            } else if (di.opsz == WORD) {
                res = (long)((short)(operand_b_l & di.mask)) + (long)((short)(operand_a_l)) + get_sreg(Extend);
            } else if (di.opsz == LONG){
                res = (long)((int)(operand_b_l & di.mask)) + (long)((int)(operand_a_l)) + get_sreg(Extend);
            }
            set_sreg(Overflow, (res > (di.sign_bit-1) || res < ((long)di.sign_bit * -1)));
            set_sreg(Extend, res_u > di.mask);
            set_sreg(Carry,  res_u > di.mask);
            set_sreg(Negative, res_u & di.sign_bit);
            set_sreg(Zero,      (res_u & di.mask) ? 0 : get_sreg(Zero));
            dst_value = res & di.mask;
            break;
        }
        case AND: {
            unsigned res = (operand_a_l & operand_b_l) & di.mask;
            set_sreg(Carry,  0);
            set_sreg(Overflow, 0);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            dst_value = res & di.mask;
            break;
        }
        case ANDItoCCR: {
            unsigned char res = sreg & (di.d_l & 0xff);
            sreg &= 0xff00;
            sreg |= res;
            break;
        }

        case ANDI:{
            auto res = (di.d_l & operand_b_l) & di.mask;
            set_sreg(Carry,  0);
            set_sreg(Overflow, 0);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            dst_value = res;
            break;
        }

        case ASR: {
            if (di.dst_type == OT_EA){
                unsigned long res = operand_b_l & di.mask;
                bool last_v = 0;
                bool is_signed = operand_b_l & di.sign_bit;
                last_v = res & 1;
                res >>= 1;
                res |= (is_signed << ((CHAR_BIT * di.opsz)-1));
                set_sreg(Extend,  last_v);
                set_sreg(Carry,   last_v);
                set_sreg(Negative, res & di.sign_bit);
                set_sreg(Zero,      (res & di.mask) == 0);
                set_sreg(Overflow, 0);
                dst_value = res & di.mask;
                break;
            }
            auto shift = di.opmode ? dregs[di.r_src] & 0x3f : (!di.r_src ? 8 : di.r_src);
            unsigned long res = dregs[di.r_dst] & di.mask;
            bool last_v = 0;
            bool is_signed = dregs[di.r_dst] & di.sign_bit;
            for (size_t i = 0; i < shift; ++i){
                last_v = res & 1;
                res >>= 1;
                res |= (is_signed << ((CHAR_BIT * di.opsz)-1));
            }
            set_sreg(Extend,  shift ? last_v : get_sreg(Extend));
            set_sreg(Carry,   shift ? last_v : 0);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            set_sreg(Overflow, 0);
            dst_value = res & di.mask;
            break;
        }

        case ASL:{
            if (di.dst_type == OT_EA){
                unsigned long res = operand_b_l & di.mask;
                unsigned last_v = res & di.sign_bit;
                res <<= 1;
                set_sreg(Extend,   last_v);
                set_sreg(Carry,   last_v);
                set_sreg(Negative, res & di.sign_bit);
                set_sreg(Overflow, ((res & di.sign_bit)) != last_v);
                set_sreg(Zero,      (res & di.mask) == 0);
                dst_value = res & di.mask;
                break;
            }
            auto shift = di.opmode ? dregs[di.r_src] & 0x3f : (!di.r_src ? 8 : di.r_src);
            bool v = false;
            unsigned long res = dregs[di.r_dst] & di.mask;
            bool is_signed = dregs[di.r_dst] & di.sign_bit;
            bool last_v{};
            for (size_t i = 0; i < shift; ++i){
                last_v = res & di.sign_bit;
                res <<= 1;
                if (((bool)(res & di.sign_bit)) != is_signed) v = true;
            }
            set_sreg(Extend,  shift ? last_v : get_sreg(Extend));
            set_sreg(Carry,   shift ? last_v : 0);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Overflow, v);
            set_sreg(Zero,      (res & di.mask) == 0);
            dst_value = res & di.mask;
            break;
        }

        case Bcc: {
            if (is_cond((ConditionCode)di.d1_b)){
                if (di.opsz == BYTE)
                    jump(opcode_pc + 2 + sign_extend_to_l((unsigned char)(di.d_l)));
                else
                    jump(opcode_pc + 2 + sign_extend_to_l((unsigned short)(di.d_l)));
            }
            break;
        }

        case BCHG: {
            auto arg = (di.src_type == OT_IMM ? di.d_l : operand_a_l);
            arg &= (di.ea_mode_dst == DataRegisterDirectMode ? 0x1f : 0x7);
            set_sreg(Zero,  !(operand_b_l & (1 << arg)));
            dst_value = operand_b_l ^ (1 << arg);
            break;
        }

        case BCLR: {
            auto arg = (di.src_type == OT_IMM ? di.d_l : operand_a_l);
            arg &= (di.ea_mode_dst == DataRegisterDirectMode ? 0x1f : 0x7);
            set_sreg(Zero,  !(operand_b_l & (1 << arg)));
            dst_value = operand_b_l & (~(1 << arg));
            break;
        }

        case BSET: {
            auto arg = (di.src_type == OT_IMM ? di.d_l : operand_a_l);
            arg &= (di.ea_mode_dst == DataRegisterDirectMode ? 0x1f : 0x7);
            set_sreg(Zero,  !(operand_b_l & (1 << arg)));
            dst_value = operand_b_l | ((1 << arg));
            break;
        }

        case BRA: {
            if (di.opsz == BYTE) jump(opcode_pc + 2 + sign_extend_to_l((unsigned char)(di.d_l)));
            else jump(opcode_pc + 2 + sign_extend_to_l((unsigned short)(di.d_l)));
            break;
        }

        case BSR: {
            SP-=4;
            fill_bus_write_req(SP, opcode_pc + 2 + (di.opsz == BYTE ? 0 : di.opsz), LONG);
            if (di.opsz == BYTE) jump(opcode_pc + 2 + sign_extend_to_l((unsigned char)(di.d_l)));
            else  jump(opcode_pc + 2 +sign_extend_to_l((unsigned short)(di.d_l)));
            break;
        }
        case BTST: {
            auto arg = (di.src_type == OT_IMM ? di.d_l : operand_a_l);
            arg &= (di.ea_mode_dst == DataRegisterDirectMode ? 0x1f : 0x7);
            set_sreg(Zero,  !(operand_b_l & (1 << arg)));
            break;
        }
        case CHK: {
            // TODO: TRAP https://github.com/larsbrinkhoff/m68k-microcode/blob/master/doc/Yacht.txt#L819C50-L838C75
            auto a = (short)(operand_a_l & di.mask);
            auto b = (short)(operand_b_l & di.mask);
            bool is_neg = b & di.sign_bit;

            // TODO: check
            set_sreg(Carry, 0);
            set_sreg(Overflow, 0);
            set_sreg(Zero, 0);
            if (is_neg){
                //   https://github.com/larsbrinkhoff/m68k-microcode/blob/master/doc/Yacht.txt#L830
                iop_push_nops(1);
                set_sreg(Negative, 1);
                fill_exception(EV_CheckInstruction, opcode_pc + di.i_sz);
            } else if (b > a) {
                set_sreg(Negative, 0);
                fill_exception(EV_CheckInstruction, opcode_pc + di.i_sz);
            } else {
                set_sreg(Negative, b & di.sign_bit);
            }
            // TODO: check - https://github.com/larsbrinkhoff/m68k-microcode/blob/master/doc/Yacht.txt#L816
            break;
        }
        case CLR: {
            set_sreg(Carry,  0);
            set_sreg(Overflow,  0);
            set_sreg(Zero,  1);
            set_sreg(Negative,  0);
            dst_value = 0;
            break;
        }

        case CMP: {
            auto a = (operand_a_l & di.mask);
            auto b = (dregs[di.r_dst] & di.mask);
            long res = b - a;
            set_sreg(Carry,  a > b);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            set_sreg(Overflow,
                     ((b & di.sign_bit) != (a & di.sign_bit)) &&
                         ((res & di.sign_bit) != (b & di.sign_bit)));
            break;
        }

        case CMPA: {
            auto a = di.opsz == LONG ? (operand_a_l & di.mask) : sign_extend_to_l((unsigned short)(operand_a_l & di.mask));
            auto b = aregs[di.r_dst];
            long res = b - a;
            set_sreg(Carry,  a > b);
            set_sreg(Negative, res & constants::LONG_SIGN_BIT);
            set_sreg(Zero,      (res & constants::LONG_MASK) == 0);
            set_sreg(Overflow,
                     ((b & constants::LONG_SIGN_BIT) != (a & constants::LONG_SIGN_BIT)) &&
                     ((res & constants::LONG_SIGN_BIT) != (b & constants::LONG_SIGN_BIT)));
            break;
        }
        case CMPI: {
            auto a = (di.d_l & di.mask);
            auto b = (operand_b_l & di.mask);
            auto res = (b - a);
            set_sreg(Carry,  a > b);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            set_sreg(Overflow,
                     ((a & di.sign_bit) != (b & di.sign_bit)) &&
                     ((res & di.sign_bit) != (b & di.sign_bit)));
            break;
        }

        case CMPM: {
            auto a = (operand_a_l & di.mask);
            auto b = (operand_b_l & di.mask);
            long res = b - a;
            set_sreg(Carry,  a > b);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            set_sreg(Overflow,
                     ((b & di.sign_bit) != (a & di.sign_bit)) &&
                     ((res & di.sign_bit) != (b & di.sign_bit)));
            break;
        }
        case DBcc: {
            if (!is_cond((ConditionCode)di.d1_b)){
                // TODO: check
                auto res = ((dregs[di.r_src]) & 0xffff)-1;
                if (sign_extend_to_l((unsigned short)res) != -1)
                    jump(opcode_pc + 2 + (sign_extend_to_l((unsigned short)di.d_l)));
                dregs[di.r_src] &= 0xffff0000;
                dregs[di.r_src] |= res;
            }
            break;
        }

        case DIVS: {
            if (!operand_a_l){
                fill_exception(EV_ZeroDivide, opcode_pc);
                break;
            }
            int res1 = ((int)dregs[di.r_dst] / (short)(operand_a_l & di.mask));
            int res2 = ((int)dregs[di.r_dst] % (short)(operand_a_l & di.mask));
            set_sreg(Carry,   0);
            set_sreg(Zero,      (res1 & di.mask) == 0);
            set_sreg(Overflow,  (res1 > std::numeric_limits<short>::max() || res1 < std::numeric_limits<short>::min())); // TODO: check bug == min
            set_sreg(Negative, (res1 & di.sign_bit) || get_sreg(Overflow));
            dregs[di.r_dst] = get_sreg(Overflow) ? dregs[di.r_dst] : (((unsigned)(res2 & 0xffff) << 16) | (res1 & 0xffff));
            break;
        }

        case DIVU: {
            if (!operand_a_l){
                fill_exception(EV_ZeroDivide, opcode_pc);
                break;
            }
            auto res1 = (dregs[di.r_dst] / operand_a_l);
            auto res2 = (dregs[di.r_dst] % operand_a_l);
            set_sreg(Carry,   0);
            set_sreg(Zero,      (res1 & di.mask) == 0);
            set_sreg(Overflow,  res1 > std::numeric_limits<unsigned short>::max());
            set_sreg(Negative, (res1 & di.sign_bit) || get_sreg(Overflow));
            dregs[di.r_dst] = get_sreg(Overflow) ? dregs[di.r_dst] : ((unsigned)(res2 & 0xffff) << 16) | (res1 & 0xffff);
            break;
        }

        case EOR: {
            auto res = ((operand_b_l & di.mask) ^ (operand_a_l & di.mask));
            set_sreg(Carry,   0);
            set_sreg(Overflow,  0);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            dst_value = res & di.mask;
            break;
        }

        case EORI: {
            auto res = ((operand_b_l & di.mask) ^ (di.d_l & di.mask));
            set_sreg(Carry,   0);
            set_sreg(Overflow,  0);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            dst_value = res & di.mask;
            break;
        }

        case EORItoCCR: {
            unsigned res = ((di.d_l & di.mask) ^ (sreg & 0x1f));
            sreg &= 0xffe0;
            sreg |= (res & 0x1f);
            break;
        }
        case EXG: {
            if (di.opmode == 0x8)      std::swap(dregs[di.r_dst], dregs[di.r_src]);
            else if (di.opmode == 0x9) std::swap(aregs[di.r_dst], aregs[di.r_src]);
            else std::swap(dregs[di.r_dst], aregs[di.r_src]);
            break;
        }
        case EXT: {
            unsigned res{};
            if (di.opmode == 0x2){
                res = (sign_extend_to_l((unsigned char)(dregs[di.r_dst] & 0xff))) & 0xffff;
            } else {
                res = sign_extend_to_l((unsigned short)(dregs[di.r_dst] & 0xffff));
            }
            set_sreg(Carry,   0);
            set_sreg(Overflow,  0);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            dst_value = res & di.mask;
            break;
        }

        case ILLEGAL: {
            fill_exception(EV_IllegalInstruction, opcode_pc);
            break;
        }
        case JMP: {
            jump(src_addr);
            break;
        }
        case JSR: {
            SP-=4;
            fill_bus_write_req(SP, opcode_pc + di.i_sz, LONG);
            jump(src_addr);
            break;
        }
        case LEA: {
            dst_value = operand_a_l;
            break;
        }
        case LINK: {
            auto a = aregs[di.r_dst];
            SP-=4;
            fill_bus_write_req(SP, a, LONG);
            aregs[di.r_dst] = SP;
            SP += sign_extend_to_l((unsigned short)di.d_l);
            break;
        }

        case LSR: {
            auto n = (di.dst_type == OT_EA ? 1 : (di.opmode ? (dregs[di.r_src & 0x7] & 0x3f) : (di.r_src & 0x7)));
            unsigned arg = di.dst_type == OT_EA ? operand_b_l : dregs[di.r_dst];
            if (n > opsz * 8) {
                set_sreg(Extend,   0);
                set_sreg(Negative, 0);
                set_sreg(Zero,      1);
                set_sreg(Carry,   0);
                set_sreg(Overflow,  0);
                dst_value = 0;
                break;
            }
            if (di.src_type == OT_IMM && !n) n = 8;
            auto res = (((unsigned long)(arg & di.mask)) >> n) & di.mask;
            set_sreg(Extend,   n != 0 ? ((arg & di.mask) >> (n - 1)) & 1 : get_sreg(Extend));
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            set_sreg(Carry,   n != 0 ? ((arg & di.mask) >> (n - 1)) & 1 : 0);
            set_sreg(Overflow,  0);
            dst_value = res & di.mask;
            break;
        }
        case LSL: {
            auto n = (di.dst_type == OT_EA ? 1 : (di.opmode ? (dregs[di.r_src & 0x7] & 0x3f) : (di.r_src & 0x7)));
            unsigned arg = di.dst_type == OT_EA ? operand_b_l : dregs[di.r_dst];
            if (n > opsz * 8) {
                set_sreg(Extend,   0);
                set_sreg(Negative, 0);
                set_sreg(Zero,      1);
                set_sreg(Carry,   0);
                set_sreg(Overflow,  0);
                dst_value = 0;
                break;
            }
            if (di.src_type == OT_IMM && !n) n = 8;
            auto res = ((unsigned long)(arg & di.mask) << n) & di.mask;
            auto bound = (opsz * 8) - n;
            set_sreg(Extend,   n != 0 ? ((arg & di.mask) >> bound) & 1 : get_sreg(Extend));
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            set_sreg(Carry,   n != 0 ? ((arg & di.mask) >> bound) & 1 : 0);
            set_sreg(Overflow,  0);
            dst_value = res & di.mask;
            break;
        }

        case MOVE: {
            set_sreg(Negative, operand_a_l & di.sign_bit);
            set_sreg(Zero,      (operand_a_l & di.mask) == 0);
            set_sreg(Carry,   0);
            set_sreg(Overflow,  0);
            dst_value = operand_a_l & di.mask;
            break;
        }

        case MOVEA: {
            dst_value = di.opsz == WORD ? sign_extend_to_l((unsigned short)(operand_a_l & di.mask)) : operand_a_l;
            break;
        }

        case MOVEtoCCR: {
            sreg &= 0xffe0;
            sreg |= (operand_a_l & 0x1f);
            break;
        }

        case MOVEfromSR: {
            dst_value = sreg;
            break;
        }

        case MOVEM: {
            unsigned short r_mask = di.d_l & 0xffff;
            // TODO: maybe refactoring
            // TODO: finish for long
            if (di.ea_mode_src != AddressRegisterIndirectPreDecMode && di.ea_mode_dst != AddressRegisterIndirectPreDecMode){
                if (di.opmode){
                    auto addr = src_addr;
                    for (int i = 0; i < 8; ++i){
                        if (r_mask & 1){
                            fill_bus_read_req(addr, di.opsz == LONG ? BRDDataRegisterH : BRDDataRegisterL_SE,di.opsz, i);
                            if (exception) break;
                            addr += di.opsz;
                        }
                        r_mask >>= 1;
                    }


                    for (int i = 0; i < 8; ++i){
                        if (r_mask & 1){
                            fill_bus_read_req(addr, di.opsz == LONG ? BRDAddressRegisterH : BRDAddressRegisterL_SE,di.opsz, i);
                            if (exception) break;
                            addr += di.opsz;
                        }
                        r_mask >>= 1;
                    }
                } else {
                    auto addr = dst_addr; // TODO: check
                    for (int i = 0; i < 8; ++i) {
                        if (r_mask & 1) {
                            fill_bus_write_req(addr,dregs[i],di.opsz);
                            if (exception) break;
                            addr += di.opsz;
                        }
                        r_mask >>= 1;
                    }

                    for (int i = 0; i < 8; ++i) {
                        if (r_mask & 1) {
                            fill_bus_write_req(addr,aregs[i],di.opsz);
                            if (exception) break;
                            addr += di.opsz;
                        }
                        r_mask >>= 1;
                    }
                }
            } else {
                if (di.opmode){
                    aregs[di.ea_reg_src] += di.opsz;
                    auto addr = src_addr+di.opsz; // TODO: check
                    for (int i = 0; i < 8; ++i){
                        if (r_mask & 1){
                            addr -= di.opsz;
                            fill_bus_read_req(addr, di.opsz == LONG ? BRDAddressRegisterH : BRDAddressRegisterL_SE ,di.opsz, 7-i);
                            if (exception) break;
                        }
                        r_mask >>= 1;
                    }

                    for (int i = 0; i < 8; ++i){
                        if (r_mask & 1){
                            addr -= di.opsz;
                            fill_bus_read_req(addr, di.opsz == LONG ? BRDDataRegisterH : BRDDataRegisterL_SE,di.opsz, 7-i);
                            if (exception) break;
                        }
                        r_mask >>= 1;
                    }

                } else {
                    aregs[di.ea_reg_dst] += di.opsz;
                    auto addr = dst_addr+di.opsz; // TODO: check
                    for (int i = 0; i < 8; ++i) {
                        if (r_mask & 1) {
                            addr -= di.opsz;
                            fill_bus_write_req(addr,aregs[7-i],di.opsz);
                            if (exception) break;
                        }
                        r_mask >>= 1;
                    }

                    for (int i = 0; i < 8; ++i) {
                        if (r_mask & 1) {
                            addr -= di.opsz;
                            fill_bus_write_req(addr,dregs[7-i],di.opsz);
                            if (exception) break;
                        }
                        r_mask >>= 1;
                    }
                }
            }
            if (di.ea_mode_dst == AddressRegisterIndirectPreDecMode)
                aregs[di.ea_reg_dst] -= ((popcount(di.d_l) * di.opsz)); // TODO: check
            if (di.ea_mode_dst == AddressRegisterIndirectPostIncMode)
                aregs[di.ea_reg_dst] += ((popcount(di.d_l) * di.opsz));
            if (di.ea_mode_src == AddressRegisterIndirectPostIncMode)
                aregs[di.ea_reg_src] += ((popcount(di.d_l) * di.opsz)-di.opsz);
            break;
        }
        case MOVEP: {
            if (di.opmode == 0x4){
                // WORD mem->reg
                // TODO: check
                fill_bus_read_req(src_addr, BRDDataRegisterB1, BYTE, di.r_dst);
                fill_bus_read_req(src_addr+2, BRDDataRegisterB0, BYTE, di.r_dst);
            } else if (di.opmode == 0x5){
                // LONG mem->reg
                fill_bus_read_req(src_addr, BRDDataRegisterB3, BYTE, di.r_dst);
                fill_bus_read_req(src_addr+2, BRDDataRegisterB2, BYTE, di.r_dst);
                fill_bus_read_req(src_addr+4, BRDDataRegisterB1, BYTE, di.r_dst);
                fill_bus_read_req(src_addr+6, BRDDataRegisterB0, BYTE, di.r_dst);
            } else if (di.opmode == 0x6) {
                // WORD reg->MEM
                fill_bus_write_req(dst_addr, (dregs[di.r_src] >> 8) & 0xff, BYTE);
                fill_bus_write_req(dst_addr+2, (dregs[di.r_src]) & 0xff, BYTE);
            } else {
                // LONG reg->MEM
                fill_bus_write_req(dst_addr, (dregs[di.r_src] >> 24) & 0xff, BYTE);
                fill_bus_write_req(dst_addr+2, (dregs[di.r_src] >> 16) & 0xff, BYTE);
                fill_bus_write_req(dst_addr+4, (dregs[di.r_src] >> 8) & 0xff, BYTE);
                fill_bus_write_req(dst_addr+6, dregs[di.r_src] & 0xff, BYTE);
            }
            break;
        }
        case MOVEQ: {
            auto res = sign_extend_to_l((unsigned char)di.d_l);
            set_sreg(Carry,   0);
            set_sreg(Overflow,  0);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero, (res & di.mask) == 0);
            dst_value = res;
            break;
        }
        case MULS: {
            long res = (long)((short)(operand_a_l & 0xffff)) * (long)((short)(operand_b_l & 0xffff));
            set_sreg(Carry,   0);
            set_sreg(Overflow,  0);
            set_sreg(Negative, res & 0x8000'0000);
            set_sreg(Zero,      res == 0);
            dst_value = res & 0xffffffff;
            break;
        }
        case MULU: {
            unsigned long res = (unsigned long)(operand_b_l & di.mask) * (unsigned long)(operand_a_l & di.mask);
            set_sreg(Carry,   0);
            set_sreg(Overflow,  0);
            set_sreg(Negative, res & 0x8000'0000);
            set_sreg(Zero,      (res & di.mask) == 0);
            dst_value = res & 0xffffffff;
            break;
        }
        // TODO: debug(435)
        case NBCD: {
            long arg = operand_b_l + get_sreg(Extend);
            long r1 = (0 - arg);
            unsigned char correction = 0;
            correction |= (((operand_b_l & 0xf) + get_sreg(Extend)) > 0) ? 0x06 : 0x0;
            correction |= (arg > 0) ? 0x60 : 0x0;
            long res = (r1 - correction) & 0xff;

            set_sreg(Carry,  arg > 0);
            set_sreg(Extend,  arg > 0);
            set_sreg(Zero,      res != 0 ? 0 : get_sreg(Zero));

            // Undefined
            set_sreg(Overflow,      ((r1 & di.sign_bit) != (correction & di.sign_bit)) &&
                                            (r1 & di.sign_bit) != (res & di.sign_bit));
            set_sreg(Negative, res & di.sign_bit);
            dst_value = res & di.mask;
            break;
        }

        case NEG: {
            long res = 0l - (operand_b_l);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Carry,  operand_b_l != 0);
            set_sreg(Extend,  operand_b_l != 0);
            set_sreg(Zero,      res == 0);
            set_sreg(Overflow, operand_b_l == di.sign_bit);
            dst_value = res & di.mask;
            break;
        }

        case NEGX: {
            long arg = (operand_b_l & di.mask) + get_sreg(Extend);
            long res = (0l - arg) & di.mask;
            set_sreg(Overflow, (operand_b_l & di.mask) == di.sign_bit && !get_sreg(Extend));
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Carry,  arg > 0);
            set_sreg(Extend,  arg > 0);
            set_sreg(Zero,      (res & di.mask) != 0 ? 0 : get_sreg(Zero));
            dst_value = res & di.mask;
            break;
        }

        case NOP: break;

        case NOT: {
            auto res = (~operand_b_l) & di.mask;
            set_sreg(Carry,  0);
            set_sreg(Overflow,  0);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      res == 0);
            dst_value = res;
            break;
        }
        case OR: {
            auto res = operand_a_l | operand_b_l;
            set_sreg(Carry,  0);
            set_sreg(Overflow,  0);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      res == 0);
            dst_value = res & di.mask;
            break;
        }
        case ORI: {
            auto res = (di.d_l & di.mask) | operand_b_l;
            set_sreg(Carry,  0);
            set_sreg(Overflow,  0);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      res == 0);
            dst_value = res & di.mask;
            break;
        }
        case ORItoCCR: {
            sreg |= (di.d_l & 0xff);
            sreg &= constants::SREG_MASK;
            break;
        }
        case PEA: {
            // TODO: check - https://github.com/larsbrinkhoff/m68k-microcode/blob/master/doc/Yacht.txt#L691
            SP-=4;
            fill_bus_write_req(SP, operand_b_l, LONG);
            break;
        }

        case ROL: {
            unsigned res{};
            unsigned char shift = (di.dst_type == OT_EA ? 1 : di.opmode ? dregs[di.r_src] % 64 : (!di.r_src ? 8 : di.r_src));
            unsigned arg = di.dst_type == OT_EA ? operand_b_l & di.mask : dregs[di.r_dst];
            if (di.opsz == BYTE){
                res = std::rotl((unsigned char)arg, shift);
            } else if (di.opsz == WORD) {
                res = std::rotl((unsigned short)arg, shift);
            } else {
                res = std::rotl((unsigned)arg, shift);
            }
            set_sreg(Carry,  shift && (res & 1));
            set_sreg(Overflow,  0);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            dst_value = res & di.mask;
            break;
        }

        // TEST:debug(231)
        case ROR: {
            unsigned res{};
            unsigned char shift = (di.dst_type == OT_EA ? 1 : di.opmode ? dregs[di.r_src] % 64 : (!di.r_src ? 8 : di.r_src));
            unsigned arg = di.dst_type == OT_EA ? operand_b_l & di.mask : dregs[di.r_dst];
            if (di.opsz == BYTE){
                res = std::rotr((unsigned char)arg, shift);
            } else if (di.opsz == WORD) {
                res = std::rotr((unsigned short)arg, shift);
            } else {
                res = std::rotr((unsigned)arg, shift);
            }
            set_sreg(Carry,  shift && (res & di.sign_bit));
            set_sreg(Overflow,  0);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            dst_value = res & di.mask;
            break;
        }

        case ROXL: {
            unsigned char shift{};
            unsigned long arg{};
            if (di.dst_type == OT_EA){
                shift = 1;
                arg = operand_b_l & di.mask;
            } else {
                shift = di.opmode ? dregs[di.r_src] % 64 : (!di.r_src ? 8 : di.r_src);
                arg = dregs[di.r_dst] & di.mask;
            }
            unsigned sz = (di.opsz * CHAR_BIT);
            arg |= (((unsigned long)get_sreg(Extend)) << sz);
            unsigned long res = rotl(arg, shift,  sz + 1);

            set_sreg(Extend, shift ? ((res >> sz) & 1) : get_sreg(Extend));
            set_sreg(Carry, shift ? ((res >> sz) & 1) :  get_sreg(Extend));
            set_sreg(Overflow,  0);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            dst_value = res & di.mask;
            break;
        }

        case ROXR: {
            unsigned char shift{};
            unsigned long arg{};
            if (di.dst_type == OT_EA){
                shift = 1;
                arg = operand_b_l & di.mask;
            } else {
                shift = di.opmode ? dregs[di.r_src] % 64 : (!di.r_src ? 8 : di.r_src);
                arg = dregs[di.r_dst] & di.mask;
            }

            unsigned sz = (di.opsz * CHAR_BIT);
            arg |= (((unsigned long)get_sreg(Extend)) << (di.opsz * CHAR_BIT));
            unsigned long res = rotr(arg, shift,  sz + 1);

            set_sreg(Extend, shift ? ((res >> sz) & 1) : get_sreg(Extend));
            set_sreg(Carry,  shift ? ((res >> sz) & 1) : get_sreg(Extend));
            set_sreg(Overflow,  0);
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            dst_value = res & di.mask;
            break;
        }

        case RTR: {
            fill_bus_read_req(SP, BRD_SREG_USER, WORD); // TODO: check
            fill_bus_read_req(SP + 2, BRD_PC_H, WORD);
            fill_bus_read_req(SP + 4, BRD_PC_L, WORD);
            SP += 6;
            break;
        }

        case RTS: {
            fill_bus_read_req(SP, BRD_PC_H, WORD);
            fill_bus_read_req(SP + 2, BRD_PC_L, WORD);
            SP += 4;
            break;
        }

        case SBCD: {
            unsigned a = di.opmode ? (operand_a_l & 0xff) : dregs[di.r_src] & 0xff;
            unsigned b = di.opmode ? (operand_b_l & 0xff) : dregs[di.r_dst] & 0xff;

            long arg = a + get_sreg(Extend);
            long r1 = (b - arg);
            unsigned char correction = 0;
            correction |= (((a & 0xf) + get_sreg(Extend)) > (b & 0xf)) ? 0x06 : 0x0;
            correction |= (arg > b) ? 0x60 : 0x0;
            long res = (r1 - correction);

            set_sreg(Carry,  r1 < 0 || res < 0);
            set_sreg(Extend,  r1 < 0 || res < 0);
            set_sreg(Zero,      res != 0 ? 0 : get_sreg(Zero));

            // Undefined
            set_sreg(Overflow,      ((r1 & di.sign_bit) != (correction & di.sign_bit)) &&
                                    (r1 & di.sign_bit) != (res & di.sign_bit));
            set_sreg(Negative, res & di.sign_bit);
            dst_value = res & di.mask;
            break;
        }

        case Scc: {
            unsigned char res = is_cond((ConditionCode)di.d1_b) ? 0xff : 0x0;
            dst_value = res;
            break;
            // TODO: check
            //  A subsequent NEG.B instruction with the same effective address can be used to change the Scc result from TRUE or FALSE to the equivalent arithmetic value (TRUE = 1, FALSE = 0).
            //  In the MC68000 and MC68008, a memory destination is read before it is written.
        }
        case SUB: {
            unsigned long res = (operand_b_l - operand_a_l) & di.mask;
            set_sreg(Extend, (operand_a_l & di.mask) > (operand_b_l & di.mask));
            set_sreg(Carry, (operand_a_l & di.mask) > (operand_b_l & di.mask));
            set_sreg(Overflow, ((operand_b_l & di.sign_bit) != (operand_a_l & di.sign_bit)) &&
                               ((res & di.sign_bit) == (operand_a_l & di.sign_bit)));
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            dst_value = res & di.mask;
            break;
        }

        case SUBA: {
            dst_value = aregs[di.r_dst] - (opsz == WORD ? sign_extend_to_l((unsigned short)operand_a_l) : operand_a_l);
            break;
        }

        case SUBI: {
            auto b = (operand_b_l & di.mask);
            auto res = (b - di.d_l);
            set_sreg(Extend, di.d_l > b);
            set_sreg(Carry, di.d_l > b);
            set_sreg(Overflow, ((b & di.sign_bit) != (di.d_l & di.sign_bit)) &&
                               ((res & di.sign_bit) == (di.d_l & di.sign_bit)));
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      (res & di.mask) == 0);
            dst_value = res & di.mask;
            break;
        }

        case SUBQ: {
            auto imm = !di.d1_b ? 8 : di.d1_b;
            auto res = (operand_b_l & di.mask) - imm;
            if (di.ea_mode_dst != AddressRegisterDirectMode){
                set_sreg(Extend, imm > (operand_b_l & di.mask));
                set_sreg(Carry,  imm > (operand_b_l & di.mask));
                set_sreg(Overflow,
                         ((imm & di.sign_bit) != (operand_b_l & di.sign_bit)) &&
                            ((res & di.sign_bit) == (imm & di.sign_bit)));
                set_sreg(Negative, res & di.sign_bit);
                set_sreg(Zero,      (res & di.mask) == 0);
            }
            dst_value = res & di.mask;
            break;
        }

        case SUBX: {
            auto a = (operand_a_l & di.mask);
            auto b = (operand_b_l & di.mask);
            long res = 0;
            bool v = false;
            // TODO: simplify
            if (di.opsz == BYTE){
                res = (long)((char)b) - (long)((char)a) - get_sreg(Extend);
            } else if (di.opsz == WORD) {
                res = (long)((short)b) - (long)((short)a) - get_sreg(Extend);
            } else if (di.opsz == LONG){
                res = (long)((int)b) - (long)((int)a) - get_sreg(Extend);
            }
            set_sreg(Extend, ((a + get_sreg(Extend))) > b);
            set_sreg(Carry,  ((a + get_sreg(Extend))) > b);
            set_sreg(Overflow, (res > (di.sign_bit-1) || res < ((long)di.sign_bit * -1)));
            set_sreg(Negative, res & di.sign_bit);
            set_sreg(Zero,      res ? 0 : get_sreg(Zero));
            dst_value = res & di.mask;
            break;
        }
        case SWAP:{
            dregs[di.r_dst] = rotl(dregs[di.r_dst], 16);
            set_sreg(Negative, dregs[di.r_dst] & 0x80'00'00'00);
            set_sreg(Zero, dregs[di.r_dst] == 0);
            set_sreg(Overflow, 0);
            set_sreg(Carry, 0);
            break;
        }
        case TAS: {
            set_sreg(Carry,  0);
            set_sreg(Overflow, 0);
            set_sreg(Negative, operand_b_l & di.sign_bit);
            set_sreg(Zero,      (operand_b_l & di.mask) == 0);
            operand_b_l |= 1 << 7;
            dst_value = operand_b_l & 0xff;
            break;
        }
        case TRAP:{
            fill_trap((ExceptionVector)(di.d1_b), opcode_pc + di.i_sz); // TODO: check
            break;
        }
        case TRAPV:{
            if (get_sreg(Overflow)){
                exception = true;
                fill_exception(EV_TRAPV, opcode_pc);
            }
            break;
        }

        case TST: {
            set_sreg(Carry,  0);
            set_sreg(Overflow, 0);
            set_sreg(Negative, operand_b_l & di.sign_bit);
            set_sreg(Zero,      (operand_b_l & di.mask) == 0);
            break;
        }

        case UNLK:{
            auto prev = SP;
            SP = aregs[di.r_dst];
            fill_bus_read_req(SP, BRDAddressRegisterH, WORD, di.r_dst);
            fill_bus_read_req(SP+2, BRDAddressRegisterL, WORD, di.r_dst);
            if (exception){
                SP = prev;
            } else {
                SP += 4;
            }
            break;
        }

        case ANDItoSR: {
            if (!get_sreg(SupervisorMode)){
                fill_exception(EV_PrivilegeViolation, opcode_pc);
                handled_exception = true;
                break;
            }
            sreg &= di.d_l;
            sreg &= constants::SREG_MASK;
            break;
        }

        case EORItoSR: {
            if (!get_sreg(SupervisorMode)){
                fill_exception(EV_PrivilegeViolation, opcode_pc);
                handled_exception = true;
                break;
            }
            sreg ^= (di.d_l);
            sreg &= constants::SREG_MASK;
            break;
        }

        case MOVEtoSR: {
            if (!get_sreg(SupervisorMode)) {
                if (di.ea_mode_src == AddressRegisterIndirectPostIncMode) // TODO: check
                    aregs[di.ea_reg_src] -= di.opsz;
                else if (di.ea_mode_src == AddressRegisterIndirectPreDecMode)
                    aregs[di.ea_reg_src] += di.opsz;
                handled_exception = true;
                fill_exception(EV_PrivilegeViolation, opcode_pc);
                break;
            }
            sreg = operand_a_l & di.mask;
            sreg &= constants::SREG_MASK;
            break;
        }

        case MOVEUSP: {
            if (!get_sreg(SupervisorMode)){
                fill_exception(EV_PrivilegeViolation, opcode_pc);
                break;
            }
            if (di.opmode)
                aregs[di.r_dst] = usp;
            else
                usp = aregs[di.r_src];
            break;
        }

        case ORItoSR: {
            if (!get_sreg(SupervisorMode)){
                fill_exception(EV_PrivilegeViolation, opcode_pc);
                break;
            }
            sreg |= (di.d_l);
            sreg &= constants::SREG_MASK;
            break;
        }

        case RESET: {
            if (!get_sreg(SupervisorMode)){
                fill_exception(EV_PrivilegeViolation, opcode_pc);
                break;
            }
            fill_bus_read_req(EV_ResetInitialSSP, BRD_SSP_H, WORD);
            fill_bus_read_req(EV_ResetInitialSSP, BRD_SSP_L, WORD);
            fill_bus_read_req(EV_ResetInitialPC, BRD_PC_H, WORD);
            fill_bus_read_req(EV_ResetInitialPC, BRD_PC_L, WORD);
            break;
        }

        case RTE: {
            if (!get_sreg(SupervisorMode)){
                exception = true;
                fill_exception(EV_PrivilegeViolation, opcode_pc + di.i_sz);
                break;
            }
            fill_bus_read_req(SP, BRD_SREG, WORD);
            fill_bus_read_req(SP+2, BRD_PC_H, WORD);
            fill_bus_read_req(SP+4, BRD_PC_L, WORD);
            SP+=6;
            break;
        }

        case STOP:{
            if (!get_sreg(SupervisorMode)){
                fill_exception(EV_PrivilegeViolation, opcode_pc);
                break;
            }
            // TODO: check
            break;
        }
    }
    try_data_and_address_regs_update(di);
}

M68K::DecodedInfo M68K::decode(unsigned short val) {
    unsigned char ea_mode = (val >> 3) & 0x7;
    unsigned char ea_reg = val & 0x7;
    auto am = to_address_mode((unsigned char)(val & 0x3f), true);

    if (((val >> 12) == 0xc) && (((val >> 4) & 0x1f) == 0x10)) {
        auto r =  (unsigned char)((val >> 3) & 0x1);
        return {
            .i = ABCD,
            .r_src = (unsigned char)(val & 0x7),
            .r_dst = (unsigned char)((val >> 9) & 0x7),
            .ea_src = r,
            .ea_dst = r,
            .opmode = r, // r/m
            .opsz = BYTE,
            .read_predec_args = (bool)r,
            .i_sz = 2,
            .src_type = (r ? OT_EA : OT_DREG),
            .dst_type = (r ? OT_EA : OT_DREG),
            .ea_reg_src = (unsigned char)(r ? (val & 0x7) : 0),
            .ea_mode_src = (r ? AddressRegisterIndirectPreDecMode : Unknown),
            .ea_reg_dst = (unsigned char)(r ? ((val >> 9) & 0x7) : 0),
            .ea_mode_dst = (r ? AddressRegisterIndirectPreDecMode : Unknown),
        };
    }


    if (unsigned char opmode = (val >> 6) & 0x7; (((val >> 12)) == 0xd)
        &&  (opmode == 0x3 || opmode == 0x7)
    ) {
        unsigned char rx = (val >> 9) & 0x7;
        OperandSize sz = (opmode == 0x3) ? WORD : LONG;
        return {
            .i =  ADDA,
            .r_dst = rx,
            .opsz = sz,
            .ea_src = (unsigned char)(val & 0x3f),
            .opmode = opmode,
            .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, sz)),
            .src_type = OT_EA,
            .dst_type = OT_AREG,
            .ea_reg_src = ea_reg,
            .ea_mode_src = am,
            .l_dst = true,
        };
    }

    if (unsigned char opmode = (val >> 6) & 0x7; (((val >> 12) & 0xf) == 0xd)
             &&
             ((opmode == 0x0 || opmode == 0x1 || opmode == 0x2)
             || ((opmode == 0x4 || opmode == 0x5 || opmode == 0x6) &&
                (ea_mode != 0x0 && ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_reg == 0x2 || ea_reg == 0x3))))
            )) {
        unsigned char rx = (val >> 9) & 0x7;
        OperandSize sz;
        switch(opmode){
            case 0b000:
            case 0b100: {sz = BYTE ;break;}
            case 0b001:
            case 0b011:
            case 0b101: {sz = WORD; break;}
            default:    {sz = LONG; break;}
        }
        bool mode = (opmode == 0b000 || opmode == 0b001 || opmode == 0b010);
        return {
            .i = ADD,
            .r_dst = (unsigned char)(mode ? rx : 0),
            .r_src = (unsigned char)(mode ? 0 : rx),
            .opsz = sz,
            .ea_src = (unsigned char)(val & 0x3f),
            .ea_dst = (unsigned char)(val & 0x3f),
            .opmode = mode,
            .i_sz = (unsigned char)(2 + ea_i_sz( val & 0x3f, sz)),
            .src_type = (mode ? OT_EA : OT_DREG),
            .dst_type = (mode ? OT_DREG : OT_EA),
            .ea_reg_src = (unsigned char)(mode ? ea_reg : 0),
            .ea_mode_src = (mode ? am : Unknown),
            .ea_reg_dst = (unsigned char)(mode ?  0 : ea_reg),
            .ea_mode_dst = (mode ?  Unknown : am),
        };
    }


    if (unsigned char sz = (val >> 6) & 0x3; sz != 0x3 && ((val >> 8) & 0xff) == 0x6 &&
        ea_mode != 0x1 && (!(ea_mode == 0x7 && (ea_reg == 0x4 || ea_reg == 0x2 || ea_reg == 0x3)))) {
        auto opsz = (OperandSize)(1 << sz);
        return {
                .i = ADDI,
                .ea_dst = (unsigned char)(val & 0x3f),
                .opsz = opsz,
                .read_imm = true,
                .i_sz = (unsigned char)(2 + ea_i_sz( val & 0x3f, opsz) + (1 << sz)),
                .src_type = OT_IMM,
                .dst_type = OT_EA,
                .ea_reg_dst = ea_reg,
                .ea_mode_dst = am,
        };
    }

     if (unsigned char sz = (val >> 6) & 0x3; sz != 0x3 && (val >> 12) == 0b0101 && !(val & 0x100) &&
             !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_reg == 0x2 || ea_reg == 0x3))) {
        unsigned char data = (val >> 9) & 0x7;
        auto opsz = (OperandSize)(1 << sz);
        return {
            .i = ADDQ,
            .d1_b = data,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opsz = opsz,
            .i_sz = (unsigned char)(2 + ea_i_sz( val & 0x3f, opsz)),
            .src_type = OT_IMM,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if ((val >> 12) == 0b1101 && (val & 0x100) && !(val & 0x30)){
        unsigned char rx = (val >> 9) & 0x7;
        unsigned char ry = (val) & 0x7;
        unsigned char sz = (val >> 6) & 0x3;
        unsigned char mode = (val >> 3) & 0x1;
        return {
            .i = ADDX,
            .r_src = ry,
            .r_dst = rx,
            .opmode = mode,
            .opsz = (OperandSize)(1 << sz),
            .i_sz = 2,
            .src_type = (mode ? OT_EA : OT_DREG),
            .dst_type = (mode ? OT_EA : OT_DREG),
            .ea_reg_src = (unsigned char)(mode ?  ry : 0),
            .ea_mode_src = (mode ? AddressRegisterIndirectPreDecMode : Unknown),
            .ea_reg_dst = (unsigned char)(mode ?  rx : 0),
            .ea_mode_dst = (mode ? AddressRegisterIndirectPreDecMode : Unknown),
        };
    }

     if (unsigned char opmode = (val >> 6) & 0x7;  (val >> 12) == 0xc && (
             (((opmode == 0x0 || opmode == 0x1 || opmode == 0x2) && (ea_mode != 0x1) ||
               ((opmode == 0x4 || opmode == 0x5 || opmode == 0x6) && (ea_mode != 0x1 && ea_mode != 0x0 &&
                                                                      !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_reg == 0x2 || ea_reg == 0x3)) )
        ))))
     ){
        unsigned char rx = (val >> 9) & 0x7;
        OperandSize opsz{};
        if (opmode == 0x0 || opmode == 0x4)
            opsz = BYTE;
        else if (opmode == 0x1 || opmode == 0x5)
            opsz = WORD;
        else
            opsz = LONG;
        bool mode = (opmode == 0b000 || opmode == 0b001 || opmode == 0b010);
        return {
            .i = AND,
            .r_dst = (unsigned char)(mode ? rx : 0),
            .r_src = (unsigned char)(mode ? 0 : rx),
            .ea_src = (unsigned char)(mode ? (val & 0x3f) : (0)),
            .ea_dst = (unsigned char)(mode ? (0) : (val & 0x3f)),
            .opsz = opsz,
            .opmode = mode,
            .i_sz = (unsigned char)(2 + ea_i_sz( val & 0x3f, opsz)),
            .src_type = (mode ? OT_EA : OT_DREG),
            .dst_type = (mode ? OT_DREG : OT_EA),
            .ea_reg_src = (unsigned char)(mode ?  ea_reg : 0),
            .ea_mode_src = (mode ? am : Unknown),
            .ea_reg_dst = (unsigned char)(mode ?  0 : ea_reg),
            .ea_mode_dst = (mode ? Unknown : am),
        };
    }

     if (unsigned char sz = (val >> 6) & 0x3; sz != 0x3 &&
     (val >> 8) == 0x2 && (ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_reg == 0x2 || ea_reg == 0x3)))){
        auto opsz = (OperandSize)(1 << sz);
        return {
            .i = ANDI,
            .d1_b = sz,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opsz = opsz,
            .read_imm = true,
            .i_sz = (unsigned char)(2 + ea_i_sz( val & 0x3f, opsz) + ((opsz == LONG) ? opsz : 2)),
            .src_type = OT_IMM,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if (val == 0x23c) {
        return {
            .i = ANDItoCCR,
            .opsz = BYTE,
            .read_imm = true,
            .i_sz = 4,
            .src_type = OT_IMM,
            .dst_type = OT_CCR,
            .sreg_only = true,
        };
    }
    if (unsigned char sz = (val >> 6) & 0x3; sz != 0x3 && (val >> 12) == 0xe && !(val & 0x18)){
        unsigned char count_reg = (val >> 9) & 0x7;
        unsigned char i_r = (val >> 5) & 1;
        unsigned char reg = (val & 0x7);
        return {
            .i = (val & 0x100) ? ASL : ASR,
            .r_src = count_reg,
            .r_dst = reg,
            .opmode = i_r,
            .opsz = (OperandSize)(1 << sz),
            .i_sz = 2,
            .src_type = (i_r ? OT_DREG : OT_IMM),
            .dst_type = OT_DREG,
        };
    }

    if ((val >> 9) == 0x70 && ((val >> 6) & 0x3) == 0x3 &&
    (ea_mode != 0x0 && ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_reg == 0x2 || ea_reg == 0x3)))){
        return {
            .i = (val & 0x100) ? ASL : ASR,
            .opsz = WORD,
            .ea_dst = (unsigned char)(val & 0x3f),
            .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, WORD)),
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }


    if (val >> 12 == 0x6 && std::any_of(std::begin(cond_code_list), std::end(cond_code_list),
                                        [val](auto el){return el == ((val >> 8) & 0xf);})) {
        unsigned char cond = (val >> 8) & 0xf;
        unsigned char d8 = val & 0xff;
        return {
            .i = Bcc,
            .d1_b = cond,
            .d_l = d8,
            .opsz = d8 ? BYTE : WORD,
            .read_imm = !d8,
            .i_sz = (unsigned char)(2 + (!d8 ? 2 : 0)),
            .dst_type = OT_LABEL,
        };
    }

    if ((val >> 6) == 0x21  &&
    (ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_reg == 0x2 || ea_reg == 0x3)))){
        return {
            .i = BCHG,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opmode = 0,
            .opsz = (am == DataRegisterDirectMode ? LONG : BYTE),
            .read_imm = true,
            .imm_sz = BYTE,
            .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, BYTE) + 2),
            .src_type = OT_IMM,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if (!(val >> 12) && ((val >> 6) & 0x7) == 0x5 &&
    (ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_reg == 0x2 || ea_reg == 0x3)))){
        unsigned char reg = (val >> 9) & 0x7;
        return {
            .i = BCHG,
            .r_src = reg,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opmode = 1,
            .opsz = (am == DataRegisterDirectMode ? LONG : BYTE),
            .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, LONG)),
            .src_type = OT_DREG,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    // TODO: check EA and imm pos
    if (!(val >> 12) && ((val >> 6) & 0x7) == 0x6 &&
    (ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_reg == 0x2 || ea_reg == 0x3)))){
        unsigned char reg = (val >> 9) & 0x7;
        return {
            .i = BCLR,
            .r_src = reg,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opmode = 1,
            .opsz = (am == DataRegisterDirectMode ? LONG : BYTE),
            .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, LONG)),
            .src_type = OT_DREG,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if ((val >> 6) == 0x22 &&
    (ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_reg == 0x2 || ea_reg == 0x3)))){
        return {
            .i = BCLR,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opmode = 0,
            .opsz = (am == DataRegisterDirectMode ? LONG : BYTE),
            .read_imm = true,
            .imm_sz = BYTE,
            .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, BYTE) + 2),
            .src_type = OT_IMM,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if ((val >> 8) == 0b0110'0000) {
        unsigned displacement = 0;
        OperandSize opsz{};
        if (auto v = (val & 0xff)){
            displacement = v;
            opsz = BYTE;
        } else {
            opsz = WORD;
        }
        return {
            .i = BRA,
            .d_l = displacement,
            .opsz = opsz,
            .read_imm = !displacement,
            .i_sz = (unsigned char)(2 + (opsz == BYTE ? 0 : opsz)),
            .dst_type = OT_LABEL,
        };
    }

    // TODO: check instruction
    if (!(val >> 12) && ((val >> 6) & 0x7) == 0x7 &&
    (ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_reg == 0x2 || ea_reg == 0x3)))){
        unsigned char reg = (val >> 9) & 0x7;
        return {
            .i = BSET,
            .r_src = reg,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opmode = 1,
            .opsz = (am == DataRegisterDirectMode ? LONG : BYTE),
            .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, LONG)),
            .src_type = OT_DREG,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    // TODO: check
    if ((val >> 6) == 0x23 &&
            (ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_reg == 0x2 || ea_reg == 0x3)))){
        return {
            .i = BSET,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opsz = (am == DataRegisterDirectMode ? LONG : BYTE),
            .opmode = 0,
            .read_imm = true,
            .imm_sz = BYTE,
            .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, BYTE) + 2),
            .src_type = OT_IMM,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if ((val >> 8) == 0b0110'0001) {
        unsigned displacement = 0;
        OperandSize opsz{};
        if (auto v = (val & 0xff)){
            displacement = v;
            opsz = BYTE;
        } else {
            opsz = WORD;
        }
        return {
            .i = BSR,
            .d_l = displacement,
            .opsz = opsz,
            .read_imm = opsz != BYTE,
            .i_sz = (unsigned char)(2 + (opsz == BYTE ? 0 : opsz)),
            .dst_type = OT_LABEL,
        };
    }

    if (!(val >> 12) && ((val >> 6) & 0x7) == 0x4 &&
            (ea_mode != 0x1)){
        unsigned char reg = (val >> 9) & 0x7;
        return {
            .i = BTST,
            .r_src = reg,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opmode = 1,
            .opsz = (am == DataRegisterDirectMode ? LONG : BYTE),
            .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, LONG)),
            .src_type = OT_DREG,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
            .sreg_only = true,
        };
    }

    if ((val >> 6) == 0x20 &&
            (ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4)))){
        return {
            .i = BTST,
            .ea_dst = (unsigned char)(val & 0x3f),
            .read_imm = true,
            .imm_sz = BYTE,
            .opmode = 0,
            .opsz = (am == DataRegisterDirectMode ? LONG : BYTE),
            .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, BYTE) + 2),
            .src_type = OT_IMM,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
            .sreg_only = true,
            .d16offset = 4,
        };
    }

        if ((val >> 12) == 0x4 && !(val & 0x40) && (((val >> 7) & 0x3) == 0x3) && ea_mode != 0x1) { // sz:WORD
        unsigned char reg = (val >> 9) & 0x7;
        return {
            .i = CHK,
            .r_dst = reg,
            .opsz = WORD,
            .ea_src = (unsigned char)(val & 0x3f),
            .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, WORD)),
            .src_type = OT_EA,
            .dst_type = OT_DREG,
            .ea_reg_src = ea_reg,
            .ea_mode_src = am,
            .sreg_only = true,
        };
    }


      if ((val >> 8) == 0x42 &&
              (ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_reg == 0x2 || ea_reg == 0x3)))){
        unsigned char sz = (val >> 6) & 0x3;
        auto opsz = (OperandSize)(1 << sz);
        return {
            .i = CLR,
            .d1_b = sz,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opsz = opsz,
            .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, opsz)),
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }


    if (unsigned char opmode = (val >> 6) & 0x7; (val >> 12) == 0xb
    && (opmode <= 2)) {
        unsigned char reg = (val >> 9) & 0x7;;
        auto opsz = (OperandSize)(1 << opmode);
        return {
            .i = CMP,
            .r_dst = reg,
            .ea_src = (unsigned char)(val & 0x3f),
            .opmode = opmode,
            .opsz = opsz,
            .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, opsz)),
            .src_type = OT_EA,
            .dst_type = OT_DREG,
            .ea_reg_src = ea_reg,
            .ea_mode_src = am,
            .sreg_only = true,
        };
    }

    if (unsigned char opmode = (val >> 6) & 0x7; (val >> 12) == 0xb &&
            (opmode == 0x7 || opmode == 0x3)
    ) {
        unsigned char reg = (val >> 9) & 0x7;
        auto  opsz = opmode == 0b111 ? LONG : WORD;
        return {
                .i = CMPA,
                .r_dst = reg,
                .ea_src = (unsigned char)(val & 0x3f),
                .opmode = opmode,
                .opsz = opsz,
                .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, opsz)),
                .src_type = OT_EA,
                .dst_type = OT_AREG,
                .ea_reg_src = ea_reg,
                .ea_mode_src = am,
                .sreg_only = true,
        };
    }

    if ((val >> 8) == 0xc &&
            (ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4)))){
        unsigned char sz = (val >> 6) & 0x3;
        auto opsz = (OperandSize)(1 << sz);
        return {
            .i = CMPI,
            .d1_b = sz,
            .opsz = opsz,
            .ea_dst = (unsigned char)(val & 0x3f),
            .read_imm = true,
            .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, opsz) + (opsz == LONG ? 4 : 2)),
            .src_type = OT_IMM,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
            .sreg_only = true,
        };
    }


    if ((val >> 12) == 0xb && ((val >> 8) & 0x1) && ((val >> 3) & 0x7) == 0x1) {
        unsigned char rx = (val >> 9) & 0x7;
        unsigned char ry = (val & 0x7);
        unsigned char sz = (val >> 6) & 0x3;
        return {
            .i = CMPM,
            .r_dst = rx,
            .r_src = ry,
            .opsz = (OperandSize)(1 << sz),
            .read_postinc_args = true,
            .i_sz = 2,
            // TODO: check
            .src_type = OT_EA,
            .dst_type = OT_EA,
            .ea_reg_src = ry,
            .ea_mode_src = AddressRegisterIndirectPostIncMode,
            .ea_reg_dst = rx,
            .ea_mode_dst = AddressRegisterIndirectPostIncMode,
            .sreg_only = true,
        };
    }

    // TODO: finish
    if ((val >> 12) == 0x5 && ((val >> 3) & 0x1f) == 0x19) {
        unsigned char cond = (val >> 8) & 0xf;
        unsigned char reg = (val & 0x7);
        return {
            .i = DBcc,
            .r_src = reg,
            .d1_b = cond,
            .opsz = WORD,
            .read_imm = true,
            .i_sz = 4,
            .src_type = OT_DREG,
            .dst_type = OT_LABEL,
        };
    }


    if ((val >> 12) == 0x8 && ((val >> 6) & 0x7) == 0x7 && ea_mode != 0x1) {
        unsigned char reg = ((val >> 9) & 0x7);
        return {
            .i = DIVS,
            .r_dst = reg,
            .ea_src = (unsigned char)(val & 0x3f),
            .i_sz = 2, // TODO: check
            .opsz = WORD,
            .src_type = OT_EA,
            .dst_type = OT_DREG, // TODO: check
            .ea_reg_src = ea_reg,
            .ea_mode_src = am,
            .sreg_only = true,
        };
    }

    if ((val >> 12) == 0x8 && ((val >> 6) & 0x7) == 0x3 && ea_mode != 0x1) {
        unsigned char reg = (val >> 9) & 0x7;
        return {
            .i = DIVU,
            .r_dst = reg,
            .ea_src = (unsigned char)(val & 0x3f),
            .opsz = WORD,
            .i_sz = 2, // TODO: check
            .src_type = OT_EA,
            .dst_type = OT_DREG,
            .ea_reg_src = ea_reg,
            .ea_mode_src = am,
            .sreg_only = true,
        };
    }


    if (unsigned char opmode = (val >> 6) & 0x7; (opmode == 0x4 || opmode == 0x5 || opmode == 0x6) && (val >> 12) == 0xb &&
            (ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_reg == 0x2 || ea_reg == 0x3)))){
        unsigned char reg = (val >> 9) & 0x7;
        OperandSize opsz{};
        if (opmode == 0x4) opsz = BYTE;
        else if (opmode == 0x5) opsz = WORD;
        else opsz = LONG;
           return {
            .i = EOR,
            .r_src = reg,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opmode = opmode,
            .opsz = opsz,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, opsz))),
            .src_type = OT_DREG,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    // TODO: check
    if ((val >> 8) == 0xa &&
            (ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_reg == 0x2 || ea_reg == 0x3)))){
        unsigned char sz = (val >> 6) & 0x3;
        auto opsz = (OperandSize)(1 << sz);
        return {
            .i = EORI,
            .d1_b = sz,
            .opsz = opsz,
            .ea_dst = (unsigned char)(val & 0x3f),
            .read_imm = true,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, opsz) + (opsz == LONG ? 4 : 2))),
            .src_type = OT_IMM,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if (val == 0xa3c) {
        return {
            .i = EORItoCCR,
            .opsz = BYTE,
            .read_imm = true,
            .i_sz = 4,
            .src_type = OT_IMM,
            .dst_type = OT_CCR,
            .sreg_only = true,
        };
    }

    if (unsigned char opmode = (val >> 3) & 0x1f;  (val >> 12) == 0xc && (val & 0x100) &&
            ((opmode == 0x8 || opmode == 0x9 || opmode == 0x11))
    ) {
        unsigned char rx = (val >> 9) & 0x7;
        unsigned char ry = (val & 0x7);
        OperandType src{};
        OperandType dst{};
        if (opmode == 0x8){
            src = OT_DREG;
            dst = OT_DREG;
        } else if (opmode == 0x9){
            src = OT_AREG;
            dst = OT_AREG;
        } else {
            src = OT_DREG;
            dst = OT_AREG;
        }
        return {
            // TODO: check
            .i = EXG,
            .r_src = ry,
            .r_dst = rx,
            .opmode = opmode,
            .i_sz = 2,
            .src_type = src,
            .dst_type = dst,
            .sreg_only = true,
        };
    }

    if (unsigned char opmode = (val >> 6) & 0x7; (val >> 9) == 0x24 && !((val >> 3) & 0x7) &&
            ((opmode == 0x2 || opmode == 0x3 || opmode == 0x7))) {
        unsigned char reg = (val & 0x7);
        return {
            .i = EXT,
            .r_dst = reg,
            .opmode = opmode,
            .opsz = opmode == 0x2 ? WORD : LONG,
            .i_sz = 2,
            .dst_type = OT_DREG, // TODO: check
        };
    }

    if (val == 0x4afc) {
        return {
            // TODO: check (nn - https://github.com/larsbrinkhoff/m68k-microcode/blob/master/doc/Yacht.txt#L956)
            .i = ILLEGAL,
            .i_sz = 2,
        };
    }

    if ((val >> 6) == 0x13b &&
        ea_mode != 0x0 && ea_mode != 0x1 && ea_mode != 0x3 && ea_mode != 0x4 && !(ea_mode == 0x7 && ea_reg == 0x4)) {
        return {
            .i = JMP,
            .ea_src = (unsigned char)(val & 0x3f), // EA
            .calc_ea = true,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, Unsized))),
            .src_type = OT_EA,
            .ea_reg_src = ea_reg,
            .ea_mode_src = am,
            .ea_addr_src = true,
        };
    }

    if ((val >> 6) == 0x13a &&
        ea_mode != 0x0 && ea_mode != 0x1 && ea_mode != 0x3 && ea_mode != 0x4 && !(ea_mode == 0x7 && ea_reg == 0x4)) {
        return {
            .i = JSR,
            .ea_src = (unsigned char)(val & 0x3f), // EA
            .calc_ea = true,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, Unsized))),
            .src_type = OT_EA,
            .ea_reg_src = ea_reg,
            .ea_mode_src = am,
            .ea_addr_src = true,
        };
    }
    
    if ((val >> 12) == 0x4 && ((val >> 6) & 0x7) == 0x7 &&
        ea_mode != 0x0 && ea_mode != 0x1 && ea_mode != 0x3 && ea_mode != 0x4 && !(ea_mode == 0x7 && ea_reg == 0x4)) {
        unsigned char reg = (val >> 9) & 0x7;
        // TODO: check
        return {
            .i = LEA,
            .r_dst = reg,
            .ea_src = (unsigned char)(val & 0x3f),
            .opsz = LONG,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, LONG))),
            .src_type = OT_EA,
            .dst_type = OT_AREG,
            .ea_reg_src = ea_reg,
            .ea_mode_src = am,
            .ea_addr_src = true,
        };
    }

    if ((val >> 3) == 0x9ca) {
        unsigned char reg = (val) & 0x7;
        return {
            .i = LINK,
            .r_dst = reg,
            .read_imm = true,
            .opsz = WORD,
            // TODO: check
            .i_sz = 4,
            .src_type = OT_IMM,
            .dst_type = OT_AREG,
            .sreg_only = true,
        };
    }

    if (unsigned char sz = (val >> 6) & 0x3;
        (val >> 12) == 0xe && ((val >> 3) & 0x3) == 0x1 && sz != 0x3) {
        unsigned char reg = (val) & 0x7;
        unsigned char i_r = (val >> 5) & 0x1;
        unsigned char count_reg = (val >> 9) & 0x7;
        return {
            .i = (val & 0x100) ? LSL : LSR,
            .d_l = (unsigned)(i_r ? 0 : count_reg),
            .r_src = count_reg,
            .r_dst = reg,
            .opmode = i_r,
            .opsz = (OperandSize)(1 << sz), // TODO: check
            .i_sz = 2,
            .src_type = (i_r ? OT_DREG : OT_IMM),
            .dst_type = OT_DREG,
        };
    }

    if ((val >> 9) == 0x71 && ((val >> 6) & 0x3) == 0x3 &&
        ea_mode != 0x0 && ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_mode == 0x3 || ea_mode == 0x2))) {
        return {
            .i = (val & 0x100) ? LSL : LSR,
            .opsz = WORD,
            .ea_dst = (unsigned char)(val & 0x3f),
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, WORD))),
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if (unsigned char ea_dst_mod = (val >> 6) & 0x7, ea_dst_reg = (val >> 9) & 0x7, sz = (val >> 12) & 0x3;
        !(val >> 14) && sz != 0x0 &&
        ea_dst_mod != 0x1 && !(ea_dst_mod == 0x7 && (ea_dst_reg == 0x4 || ea_dst_reg == 0x3 || ea_dst_reg == 0x2))) {
        OperandSize opsz{};
        if (sz == 0x1){
            opsz = BYTE;
        } else if (sz == 0x3) {
            opsz = WORD;
        } else {
            opsz = LONG;
        }
        return {
            .i = MOVE,
            .ea_src = (unsigned char)(val & 0x3f),
            .ea_dst = (unsigned char)((val >> 6) & 0x3f),
            .opsz = opsz,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, opsz) + ea_i_sz(((val >> 6) & 0x3f), opsz, false))),
            .src_type = OT_EA,
            .dst_type = OT_EA,
            .ea_reg_src = ea_reg,
            .ea_mode_src = am,
            .ea_reg_dst = (unsigned char)((val >> 9) & 0x7),
            .ea_mode_dst = to_address_mode((unsigned char)((val >> 6) & 0x3f), false),
            .ea_addr_dst = true,
        };
    }

    if (unsigned char sz = (val >> 12) & 0x3;
        !(val >> 14) && (sz == 0x3 || sz == 0x2) && ((val >> 6) & 0x7) == 0x1) {
        unsigned char dst = (val >> 9) & 0x7;
        OperandSize opsz{};
        if (sz == 0x3){
            opsz = WORD;
        } else {
            opsz = LONG;
        }
        return {
            .i = MOVEA,
            .r_dst = dst,
            .ea_src = (unsigned char)(val & 0x3f),
            .opsz = opsz,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, opsz))),
            .src_type = OT_EA,
            .dst_type = OT_AREG,
            .ea_reg_src = ea_reg,
            .ea_mode_src = am,
            .l_dst = true,
        };
    }


    if ((val >> 6) == 0x113 && ea_mode != 0x1){
        return {
            .i = MOVEtoCCR,
            .ea_src = (unsigned char)(val & 0x3f),
            .opsz = WORD,
            .i_sz = 2,
            .src_type = OT_EA,
            .dst_type = OT_CCR,
            .ea_reg_src = ea_reg,
            .ea_mode_src = am,
            .sreg_only = true,
        };
    }

    if ((val >> 6) == 0x103 &&
        ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_mode == 0x3 || ea_mode == 0x2))) {
        return {
            .i = MOVEfromSR,
            .d1_b = (unsigned char)(val & 0x3f),
            .opsz = WORD,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, WORD))),
            .src_type = OT_CCR,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    // TODO: check
    if (unsigned char dr = (val >> 10) & 0x1; (val >> 11) == 0x9 && ((val >> 7) & 0x7) == 0x1 &&
            ((dr == 0x0 && ea_mode != 0x0 && ea_mode != 0x1 && ea_mode != 0x3 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_mode == 0x3 || ea_mode == 0x2)))
            || (dr == 0x1 && ea_mode != 0x0 && ea_mode != 0x1 && ea_mode != 0x4 && !(ea_mode == 0x7 && ea_reg == 0x4)
            ))) {
        unsigned char sz = (val >> 6) & 0x1;
        auto opsz = !sz ? WORD : LONG;
        return {
            .i = MOVEM,
            .opmode = dr,
            .ea_src =  (dr ? (unsigned char)(val & 0x3f) : (unsigned char)0),
            .ea_dst = (dr ? (unsigned char)0 : (unsigned char)(val & 0x3f)),
            .opsz = opsz,
            .read_imm = true,
            .imm_sz = WORD,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, opsz) + 2)),
            // TODO: check
            .src_type = (dr ? OT_EA : OT_LIST),
            .dst_type = (dr ? OT_LIST : OT_EA),
            .ea_reg_src = (unsigned char)(dr ? ea_reg : 0),
            .ea_mode_src = (dr ? am : Unknown),
            .ea_reg_dst = (unsigned char)(dr ? 0 : ea_reg),
            .ea_mode_dst = (dr ? Unknown : am),
            .ea_addr_dst = true,
            .d16offset = 4,
            .sreg_only = true
        };
    }

    if (!(val >> 12)  && ((val >> 3) & 0x7) == 0x1) {
        unsigned char data_reg = (val >> 9) & 0x7;
        unsigned char opmode = (val >> 6) & 0x7;
        unsigned char address_reg = val & 0x7;
        bool is_op1 = (opmode == 0x4 || opmode == 0x5);
        return {
            .i = MOVEP,
            .r_src = (unsigned char)(is_op1 ? 0 : data_reg),
            .r_dst = (unsigned char)(is_op1 ? data_reg : 0),
            .opmode = opmode,
            .i_sz = (opmode == 0x4 || opmode == 0x6) ? WORD : LONG,
            .src_type = (is_op1 ? OT_EA : OT_DREG),
            .dst_type = (is_op1 ? OT_DREG : OT_EA),
            .ea_reg_src = (unsigned char)(is_op1 ? address_reg : 0),
            .ea_mode_src = (is_op1 ? AddressRegisterIndirectDisplacementMode : Unknown),
            .ea_reg_dst = (unsigned char)(is_op1 ? 0 : address_reg),
            .ea_mode_dst = (is_op1 ? Unknown : AddressRegisterIndirectDisplacementMode),
            .ea_addr_dst = true,
            .sreg_only = true,
        };
    }

    if ((val >> 12) == 0x7 && !(val & 0x100)) {
        unsigned char reg = (val >> 9) & 0x7;
        unsigned char data = val & 0xff;
        return {
            .i = MOVEQ,
            .r_dst = reg,
            .d_l = data,
            .opsz = LONG,
            .i_sz = 2,
            .src_type = OT_IMM,
            .dst_type = OT_DREG,
        };
    }

    if ((val >> 12) == 0xc && ((val >> 6) & 0x7) == 0x7 && ea_mode != 0x1) {
        unsigned char reg = (val >> 9) & 0x7;
        return {
            .i = MULS,
            .r_dst = reg,
            .ea_src = (unsigned char)(val & 0x3f),
            .opsz = WORD,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, WORD))),
            .src_type = OT_EA,
            .dst_type = OT_DREG,
            .ea_reg_src = ea_reg,
            .ea_mode_src = am,
            .l_dst = true,
        };
    }

    if ((val >> 12) == 0xc && ((val >> 6) & 0x7) == 0x3 && ea_mode != 0x1) {
        unsigned char reg = (val >> 9) & 0x7;
        return {
            .i = MULU,
            .r_dst = reg,
            .ea_src = (unsigned char)(val & 0x3f),
            .opsz = WORD,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, WORD))),
            .src_type = OT_EA,
            .dst_type = OT_DREG,
            .ea_reg_src = ea_reg,
            .ea_mode_src = am,
            .l_dst = true,
        };
    }


    if ((val >> 6) == 0x120 &&
        ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_mode == 0x3 || ea_mode == 0x2))) {
        return {
            .i = NBCD,
            .d1_b = (unsigned char)(val & 0x3f),
            .ea_dst = (unsigned char)(val & 0x3f),
            .opsz = BYTE,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, BYTE))),
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if ((val >> 8) == 0x44 &&
        ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_mode == 0x3 || ea_mode == 0x2))) {
        unsigned char sz = ((val >> 6) & 0x3);
        auto opsz = (OperandSize)(1 << sz);
        return {
            .i = NEG,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opsz = opsz,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f,opsz))),
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if ((val >> 8) == 0x40 &&
        ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_mode == 0x3 || ea_mode == 0x2))) {
        unsigned char sz = (val >> 6) & 0x3;
        auto opsz = (OperandSize)(1 << sz);
        return {
            .i = NEGX,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opsz = opsz,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, opsz))),
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if (val == 0x4e71) {
        return {
            .i = NOP,
            .i_sz = 2,
        };
    }

    if ((val >> 8) == 0x46 && ((val >> 6) & 0x3) != 0x3 &&
        ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_mode == 0x3 || ea_mode == 0x2))) {
        unsigned char sz = (val >> 6) & 0x3;
        auto opsz = (OperandSize)(1 << sz);
        return {
            .i = NOT,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opsz = opsz,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, opsz))),
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }
    
    if (unsigned char opmode = (val >> 6) & 0x7; (val >> 12) == 0x8 &&
            (((opmode == 0x0 || opmode == 0x1 || opmode == 0x2) && ea_mode != 0x1) ||
             (opmode == 0x4 || opmode == 0x5 || opmode == 0x6) &&
             ea_mode != 0x0 && ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_mode == 0x3 || ea_mode == 0x2))
            )) {
        unsigned char reg = (val >> 9) & 0x7;
        OperandSize opsz{};
        if (opmode == 0x0 || opmode == 0x4){
            opsz = BYTE;
        } else if (opmode == 0x1 || opmode == 0x5){
            opsz = WORD;
        } else {
            opsz = LONG;
        }
        auto mode = (unsigned char)((opmode == 0x0 || opmode == 0x1 || opmode == 0x2) ? 1 : 0);
        return {
            .i = OR,
            .r_dst = (unsigned char)(mode ? reg : 0),
            .r_src = (unsigned char)(mode ? 0 : reg),
            .opmode = mode,
            .opsz = opsz,
            .ea_src = (unsigned char)(mode ? (val & 0x3f) : 0),
            .ea_dst = (unsigned char)(mode ? 0 : (val & 0x3f)),


            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, opsz))),
            .src_type = (mode ? OT_EA : OT_DREG),
            .dst_type = (mode ? OT_DREG : OT_EA),
            .ea_reg_src = (unsigned char)(mode ? ea_reg : 0),
            .ea_mode_src = (mode ? am : Unknown),
            .ea_reg_dst = (unsigned char)(mode ? 0 : ea_reg),
            .ea_mode_dst = (mode ? Unknown : am),
        };
    }

    if (unsigned char sz = (val >> 6) & 0x3; !(val >> 8) && sz != 0x3 &&
        ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_mode == 0x3 || ea_mode == 0x2))) {
        auto opsz = (OperandSize)(1 << sz);
        return {
            .i = ORI,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opsz = opsz,
            .read_imm = true,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, opsz) + (opsz == LONG ? 4 : 2))),
            .src_type = OT_IMM,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if (val == 0x3c) {
        return {
            .i = ORItoCCR,
            .read_imm = true,
            .opsz = BYTE,
            .i_sz = 4,
            .src_type = OT_IMM,
            .dst_type = OT_CCR,
            .sreg_only = true,
        };
    }


    if ((val >> 6) == 0x121 &&
        ea_mode != 0x0 && ea_mode != 0x1 && ea_mode != 0x3 && ea_mode != 0x4 &&
        !(ea_mode == 0x7 && ea_reg == 0x4)) {
        return {
            .i = PEA,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opsz = LONG,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, LONG))),
            .dst_type = OT_EA, // TODO: check
            .ea_reg_dst= ea_reg,
            .ea_mode_dst = am,
            .ea_addr_dst = true,
        };
    }

    if (unsigned char sz = (val >> 6) & 0x3; sz != 0x3 &&  (val >> 12) == 0xe && ((val >> 3) & 0x3) == 0x3) {
        unsigned char count_reg = (val >> 9) & 0x7;
        unsigned char i_r = val & 0x20;
        return {
            .i = (val & 0x100) ?  ROL : ROR,
            .r_src = count_reg,
            .r_dst = (unsigned char)(val & 0x7),
            .opmode = i_r,
            .opsz = (OperandSize)(1 << sz),
            .i_sz = 2,
            .src_type = (i_r ? OT_DREG : OT_IMM),
            .dst_type = OT_DREG,
        };
    }

    if ((val >> 9) == 0x73 && ((val >> 6) & 0x3) == 0x3 &&
        ea_mode != 0x0 && ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_mode == 0x3 || ea_mode == 0x2))) {
        return {
            .i = (val & 0x100) ?  ROL : ROR,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opsz = WORD,
            .i_sz = 2,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    // TODO: check
    if (unsigned char sz = (val >> 6) & 0x3; sz != 0x3 && (val >> 12) == 0xe && ((val >> 3) & 0x3) == 0x2) {
        unsigned char count_reg = (val >> 9) & 0x7;
        unsigned char reg = val & 0x7;
        unsigned char i_r = (val >> 5) & 0x1;
        return {
            .i = (val & 0x100) ? ROXL : ROXR,
            .r_src = count_reg,
            .r_dst = reg,
            .opmode = i_r,
            .opsz = (OperandSize)(1 << sz),
            .i_sz = 2,
            .src_type = (i_r ? OT_DREG : OT_IMM),
            .dst_type = OT_DREG,
        };
    }

    if ((val >> 9) == 0x72 && ((val >> 6) & 0x3) == 0x3 &&
        ea_mode != 0x0 && ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_mode == 0x3 || ea_mode == 0x2))) {
        return {
            .i = (val & 0x100) ? ROXL : ROXR,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opsz = WORD,
            .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, WORD)),
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if (val == 0x4e77) {
        return {
            .i = RTR,
            .i_sz = 2,
            .sreg_only = true,
        };
    }

    if (val == 0x4e75) {
        return {
            .i = RTS,
            .i_sz = 2,
        };
    }

    if ((val >> 12) == 0x8 && ((val >> 4) & 0x1f) == 0x10) {
        unsigned char rx = val & 0x7;
        unsigned char ry = (val >> 9) & 0x7;
        unsigned char rm = (val >> 3) & 0x1;
        return {
            .i = SBCD,
            .r_dst = ry,
            .r_src = rx,
            .ea_src = rm,
            .ea_dst = rm,
            .opmode = rm,
            .opsz = BYTE,
            .read_predec_args = true,
            .i_sz = 2,
            // TODO: check
            .src_type = (rm ? OT_EA : OT_DREG),
            .dst_type = (rm ? OT_EA : OT_DREG),
            .ea_reg_src = (unsigned char)(rm ? rx : 0),
            .ea_mode_src = (rm ? AddressRegisterIndirectPreDecMode : Unknown),
            .ea_reg_dst = (unsigned char)(rm ? ry : 0),
            .ea_mode_dst = (rm ? AddressRegisterIndirectPreDecMode : Unknown),
        };
    }

    if ((val >> 12) == 0x5 && ((val >> 6) & 0x3) == 0x3 &&
        ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_mode == 0x3 || ea_mode == 0x2))) {
        unsigned char cond = (val >> 8) & 0xf;
        return {
            .i = Scc,
            .d1_b = cond,
            .opsz = BYTE,
            .ea_dst = (unsigned char)(val & 0x3f),
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, BYTE))),
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if (unsigned char opmode = (val >> 6) & 0x7; (val >> 12) == 0x9 &&
            ((opmode == 0x0 || opmode == 0x1 || opmode == 0x2) ||
                    ((opmode == 0x4 || opmode == 0x5 || opmode == 0x6) &&
                    (ea_mode != 0x0 || ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_mode == 0x3 || ea_mode == 0x2)))
                    )
                    // TODO: check
            ) && !((opmode == 0x4 || opmode == 0x0 || opmode == 0x5 || opmode == 0x6) && ea_mode == 0x1)
             && !((opmode == 0x4 || opmode == 0x5 || opmode == 0x6) && (ea_mode == 0x0)
            )) {
        unsigned char reg = (val >> 9) & 0x7;
        OperandSize opsz{};
        if (opmode == 0x0 || opmode == 0x4){
            opsz = BYTE;
        } else if (opmode == 0x1 || opmode == 0x5) {
            opsz = WORD;
        } else {
            opsz = LONG;
        }
        auto mode = !(opmode == 0x0 || opmode == 0x1 || opmode == 0x2);
        return {
            .i =  SUB,
            .r_dst = (unsigned char)(mode ? 0 : reg),
            .r_src = (unsigned char)(mode ? reg : 0),
            .opmode = mode,
            .ea_src = (unsigned char)(mode ?  0 : (val & 0x3f)),
            .ea_dst = (unsigned char)(mode ? (val & 0x3f) : 0),
            .opsz = opsz,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, opsz))),
            .src_type = (mode ? OT_DREG : OT_EA),
            .dst_type = (mode ? OT_EA : OT_DREG),
            .ea_reg_src = (unsigned char)(mode ? 0 : ea_reg),
            .ea_mode_src = (mode ? Unknown : am),
            .ea_reg_dst = (unsigned char)(mode ? ea_reg : 0),
            .ea_mode_dst = (mode ? am : Unknown),
        };
    }

    if (unsigned char opmode = (val >> 6) & 0x7;
        (val >> 12) == 0x9 && (opmode == 0b11 || opmode == 0b111)) {
        unsigned char reg = (val >> 9) & 0x7;
        OperandSize opsz{};
        if (opmode == 0b11){
            opsz = WORD;
        } else {
            opsz = LONG;
        }
        return {
            .i = SUBA,
            .r_dst = reg,
            .opmode = opmode, // TODO: check
            .ea_src = (unsigned char)(val & 0x3f),
            .opsz = opsz,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, opsz))),
            // TODO: check
            .src_type = OT_EA,
            .dst_type = OT_AREG,
            .ea_reg_src = ea_reg,
            .ea_mode_src = am,
            .l_dst = true,
        };
    }


    if (unsigned char sz = (val >> 6) & 0x3; (val >> 8) == 0x4 && sz != 0x3 &&
        ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_mode == 0x3 || ea_mode == 0x2))) {
        auto opsz = (OperandSize)(1 << sz);
        return {
            .i = SUBI,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opsz = opsz,
            .read_imm = true,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, opsz) + (opsz == LONG ? 4 : 2))),
            .src_type = OT_IMM,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if ((val >> 12) == 0x5 && ((val >> 8) & 0x1) &&
             !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_mode == 0x3 || ea_mode == 0x2))) {
        unsigned char data = (val >> 9) & 0x7;
        unsigned char sz = (val >> 6) & 0x3;
        auto opsz = (OperandSize)(1 << sz);
        return {
            .i = SUBQ,
            .d1_b = data,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opsz = opsz,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, opsz))),
            .src_type = OT_IMM,
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if ((val >> 12) == 0x9 && ((val >> 8) & 0x1) && !((val >> 4) & 0x3)) {
        unsigned char rx = val & 0x7;
        unsigned char ry = (val >> 9) & 0x7;
        unsigned char sz = (val >> 6) & 0x3;
        unsigned char rm = (val >> 3) & 0x1;
        return {
            .i = SUBX,
            .r_dst = ry,
            .r_src = rx,
            .d1_b = sz,
            .opmode = rm,
            .read_predec_args = !!rm,
            .opsz = (OperandSize)(1 << sz),
            .i_sz = 2,
            .src_type = (rm ? OT_EA : OT_DREG),
            .dst_type = (rm ? OT_EA : OT_DREG),
            .ea_reg_src = (unsigned char)(rm ? rx : 0),
            .ea_mode_src = (rm ? AddressRegisterIndirectPreDecMode : Unknown),
            .ea_reg_dst = (unsigned char)(rm ? ry : 0),
            .ea_mode_dst = (rm ? AddressRegisterIndirectPreDecMode : Unknown),
        };
    }

    if ((val >> 3) == 0x908) {
        unsigned char reg = val & 0x7;
        return {
            .i = SWAP,
            .r_dst = reg,
            .opsz = WORD,
            .i_sz = 2,
            .dst_type = OT_DREG,
            .sreg_only = true,
        };
    }

    if ((val >> 6) == 0x12b &&
        ea_mode != 0x1 && !(ea_mode == 0x7 && (ea_reg == 0x4 || ea_mode == 0x3 || ea_mode == 0x2))) {
        unsigned char reg = val & 0x7;
        return {
            .i = TAS,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opsz = BYTE,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, BYTE))),
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
        };
    }

    if ((val >> 4) == 0x4e4) {
        unsigned char vec = val & 0xf;
        return {
            .i = TRAP,
            .d1_b = vec,
            .i_sz = 2,
            // TODO: check
            .dst_type = OT_IMM,
        };
    }

    if (val == 0x4e76) {
        return {
            .i = TRAPV,
            .i_sz = 2,
        };
    }


    if ((val >> 8) == 0x4a) {
        unsigned char sz = (val >> 6) & 0x3;
        auto opsz = (OperandSize)(1 << sz);
        return {
            .i = TST,
            .ea_dst = (unsigned char)(val & 0x3f),
            .opsz = opsz,
            .i_sz = ((unsigned char)(2 + ea_i_sz(val & 0x3f, opsz))),
            .dst_type = OT_EA,
            .ea_reg_dst = ea_reg,
            .ea_mode_dst = am,
            .sreg_only = true,
        };
    }

    if ((val >> 3) == 0x9cb) {
        unsigned char reg = val & 0x7;
        return {
            .i = UNLK,
            .r_dst = reg,
            .i_sz = 2,
            .dst_type = OT_AREG,
        };
    }

    if (val == 0x27c){
        return {
            .i = ANDItoSR,
            .opsz = WORD,
            .read_imm = true,
            .i_sz = 4,
            .src_type = OT_IMM,
            .dst_type = OT_SR,
            .sreg_only = true,
        };
    }

    if (val == 0xa7c){
        return {
            .i = EORItoSR,
            .opsz = WORD,
            .read_imm = true,
            .i_sz = 4,
            .src_type = OT_IMM,
            .dst_type = OT_SR,
            .sreg_only = true,
        };
    }

    if ((val >> 6) == 0x11b && ea_mode != 0x1){
        return {
            .i = MOVEtoSR,
            .opsz = WORD,
            .ea_src = (unsigned char)(val & 0x3f),
            .i_sz = (unsigned char)(2 + ea_i_sz(val & 0x3f, WORD)),
            .src_type = OT_EA,
            .dst_type = OT_SR,
            .ea_reg_src = ea_reg,
            .ea_mode_src = am,
            .sreg_only = true,
        };
    }

    if ((val >> 4) == 0x4e6){
        unsigned char dr = (val >> 3) & 0x1;
        return {
            .i = MOVEUSP,
            .r_src =  (dr ? (unsigned char)0 : (unsigned char)(val & 0x7)),
            .r_dst =  (dr ? (unsigned char)(val & 0x7) : (unsigned char)0),
            .opmode = dr,
            .opsz = LONG,
            .i_sz = 2,
            .src_type = (dr ? OT_USP : OT_AREG),
            .dst_type = (dr ? OT_AREG : OT_USP),
            .sreg_only = true,
        };
    }

    if (val == 0x7c)  return  {
        .i = ORItoSR,
        .opsz = WORD,
        .read_imm = true,
        .i_sz = 4,
        .src_type = OT_IMM,
        .dst_type = OT_SR,
        .sreg_only = true,
    };
    if (val == 0x4e70) return {.i = RESET, .i_sz = 2};
    if (val == 0x4e73) return {.i = RTE, .i_sz = 2};
    if (val == 0x4e72) return {
        .i = STOP,
        .i_sz = 4,
        .dst_type = OT_IMM,
    };
    return {.i_sz = 2,.unknown = true};
}


unsigned M68K::read_mem(M68K::OperandSize sz, const unsigned char* mem) {
    switch (sz) {
        case BYTE: return (*mem + 1) & 0xff;
        case WORD: return (((*(mem + 1))) | (((unsigned)(*mem)) << 8));
        default:
            return ((unsigned)(*mem) << 24) |
                   ((unsigned)(*(mem + 1))) << 16 |
                   ((unsigned)((*(mem + 2)) << 8)) |
                   *(mem + 3);
    }
}

std::pair<SmallString<128>, size_t> M68K::read_operand(const M68K::DecodedInfo& di, unsigned pc, bool src, const unsigned char* mem, unsigned char* base) {
    OperandType ot = src ? di.src_type : di.dst_type;
    SmallString<128> res{};
    size_t step = 0;
    if (ot == OT_IMM) {
        if (di.read_imm){
            auto imm = read_mem(di.opsz == LONG ? LONG : WORD, mem);
            if (di.opsz == BYTE) imm &= 0xff;
            if (imm < 128)
                res += str_num_template<128,false>("#&", imm, true);
            else
                res += str_num_template<128>("#$&", imm);
            step += (di.opsz == LONG) ? 4 : 2;

        } else {
            // TODO: sign extend
            res += SmallString<128>(di.d_l);
        }
    } else if (ot == OT_EA) {
        // TODO: MOVE
        if (di.i == MOVE && !src) {
            auto [ea_str, s] = ea_to_str<false>(src ? di.ea_src : di.ea_dst, di.opsz, mem);
            res += ea_str;
            step = s;
        } else if (di.i == MOVEM) {
            auto [ea_str, s] = ea_to_str(src ? di.ea_src : di.ea_dst, di.opsz, mem + (src ? 2 : 0));
            res += ea_str;
            step = s;
        } else {
            auto [ea_str, s] = ea_to_str(src ? di.ea_src : di.ea_dst, di.opsz, mem);
            res += ea_str;
            step = s;
        }
    } else if (ot == OT_DREG || ot == OT_AREG){
        res.push(ot == OT_DREG ? 'd' : 'a');
        res.push('0' + (src ? (char)di.r_src : (char)di.r_dst));
    } else if (ot == OT_CCR){
        res.push("CCR");
    } else if (ot == OT_SR) { // TODO: check
        res.push("SR");
    } else if (ot == OT_LABEL) {
            auto offset = (di.opsz == WORD || di.i == DBcc) ?  sign_extend_to_l((unsigned short)read_mem(di.opsz, mem)) :
                          sign_extend_to_l((unsigned char)di.d_l);
            res += SmallString<128>(offset, false, true);
            res += str_num_template<128>(" <&>", ((int)(pc + 2) + (int)(offset))); // TODO: check
            step += di.opsz;
    } else if (ot == OT_USP){
        res.push("USP");
    } else if (ot == OT_LIST){
        auto am = to_address_mode(src ? di.ea_dst : di.ea_src, true);
        // 0 0 0 0 0 0
        unsigned short mask = read_mem(WORD, base + pc + 2);
        step += 2;
        if (am == AddressRegisterIndirectPreDecMode)
            mask = reverse_bits(mask);
        // TODO: check
        unsigned char count = 0;
        for (size_t i = 0; i < 8; ++i){
            auto v = mask & (1 << i);
            if (v && !count){
                res.push('d');
                res.push('0' + i);
            } else if (v && count == 1) {
                res.push('-');
            } else if (!v && count){
                if (count == 1) res.push('/');
                else {res.push('d'); res.push('0' + i-1);}
                count = 0;
            }
            if (v) ++count;
        }
        if (count) {res.push("d7");}
        count = 0;

        res.push(',');

        for (size_t i = 8; i < 16; ++i){
            auto v = mask & (1 << i);
            if (v && !count){
                res.push('a');
                res.push('0' + (i-8));
            } else if (v && count == 1) {
                res.push('-');
            } else if (!v && count){
                if (count == 1) res.push('/');
                else {res.push('a'); res.push('0' + (i-8)-1);}
                count = 0;
            }
            if (v) ++count;
        }
        if (count) {res.push("a7");}
    }
    return {res,step};
}

