#ifndef SMD_CPU_HPP
#define SMD_CPU_HPP
#include <queue>
#include <algorithm>
#include "BUS.hpp"
#include "Simple.hpp"
struct M68K {
    // SPR
    unsigned pc{};
    // User stack pointer
    unsigned usp{};
    // Supervisor stack pointer
    unsigned ssp{};

    enum ConditionCode: unsigned char {
        CC_BRA=0x0, CC_BSR=0x1,
        CC_CC=0x4,CC_CS=0x5,CC_EQ=0x7,
        CC_GE=0xC,CC_GT=0xe,CC_HI=0x2,CC_LE=0xf,
        CC_LS=0x3,CC_LT=0xd,CC_MI=0xb,CC_NE=0x6,CC_PL=0xa,CC_VC=0x8,CC_VS=0x9,
    };
    static constexpr unsigned char cond_code_list[] = {
            CC_CC,CC_CS,CC_EQ,
            CC_GE,CC_GT,CC_HI,CC_LE,
            CC_LS,CC_LT,CC_MI,CC_NE,CC_PL,CC_VC, CC_VS
    };

    // TODO: exception handing
    enum ExceptionVector {
        EV_ResetInitialSSP=0x0,
        EV_ResetInitialPC=0x4,
        EV_AccessFault=0x8,
        EV_AddressErr=0xc,
        EV_IllegalInstruction=0x10,
        EV_ZeroDivide=0x14,
        EV_CheckInstruction=0x18,
        EV_TRAPV=0x1c,
        EV_PrivilegeViolation=0x20,
        EV_Trace=0x24,
    };

    bool is_cond(ConditionCode cc);

    // Status register
    unsigned short sreg{};
    enum SREG: unsigned short {
        Carry=0x1,Overflow=0x2,Zero=0x4,Negative=0x8,Extend=0x10,
        Interrupt0=0x100,Interrupt1=0x200,Interrupt2=0x400,
        SupervisorMode=0x2000,TraceMode0=0x4000,TraceMode1=0x8000
    };
    inline void set_sreg(SREG s, bool val){
        sreg &= ~s;
        sreg |= (val ? s : 0);
    }
    inline bool get_sreg(SREG s) const{
        return sreg & s;
    }
    #define SP (!get_sreg(SupervisorMode) ? usp : ssp)

    // GPR
    // Data registers
    unsigned dregs[8]{};
    
    // Address registers
    struct Aregs {
        M68K* cpu;
        unsigned regs[7]{};
        inline unsigned& operator[](size_t i){
            return i == 7 ? (!cpu->get_sreg(SupervisorMode) ? cpu->usp : cpu->ssp) : regs[i];
        }
        inline size_t size() const {
            return std::size(regs);
        }
    } aregs;

    M68K(){aregs.cpu = this;}

    enum OperandSize: unsigned char {Unsized=0x0,BYTE=0x1,WORD=0x2,LONG=0x4};

    unsigned short opcode{};
    OperandSize opsz = BYTE;
    size_t exec_cycles = 0;
    unsigned opcode_pc = 0;
    unsigned d_offset = 0;

    bool exception = false;
    bool handled_exception = false;
    bool was_exception = false; // for tests
    ExceptionVector exception_vector{};
    unsigned exception_address{};
    bool exception_read_op = false;
    bool exception_prefetch = false;
    bool instruction_finish = false;

    inline bool is_bad_address(unsigned address,  bool read, bool prefetch){
        if (address & 1) {
            exception = true;
            exception_vector = EV_AddressErr;
            exception_address = address;
            exception_prefetch = prefetch;
            exception_read_op = read;
            fc = to_fc(prefetch);
            return true;
        }
        return false;
    }


    enum FunctionCode {
        FC_USER_DATA=1,
        FC_USER_PROGRAM=2,
        FC_SUPERVISOR_DATA=5,
        FC_SUPERVISOR_PROGRAM=6,
        FC_CPU_SPACE=7
    } fc;

    inline unsigned short gen_ssw(){
        auto op = opcode & 0xffe0;
        op |= (exception_read_op << 4);
        op |= ((fc == FC_USER_PROGRAM || fc == FC_SUPERVISOR_PROGRAM) << 3); // TODO: check
        op |= fc;
        return op;
    }
    // TODO: groups - https://github.com/larsbrinkhoff/m68k-microcode/blob/master/doc/Yacht.txt#L1543C1-L1556C81
    inline void fill_exception(ExceptionVector ev, unsigned saved_pc){
        iops_q.clear();
        auto prev_sreg = sreg;
        auto ssw = gen_ssw();
        set_sreg(SupervisorMode, true);
        set_sreg(TraceMode1, false);
        SP-=4;
// TODO: check
//        if (!((!di.ready_src && di.ea_mode_src == AddressRegisterIndirectPreDecMode) ||
//        (di.ea_mode_dst == AddressRegisterIndirectPreDecMode)))
//            saved_pc -= 2;
        fill_bus_write_req(SP, saved_pc, LONG);
        SP-=2;
        fill_bus_write_req(SP, prev_sreg, WORD);
        if (ev == EV_AddressErr) { // + bus error / reset
            set_sreg(TraceMode1, 0);
            SP-=2;
            fill_bus_write_req(SP, opcode, WORD);
            SP-=4;
            fill_bus_write_req(SP, exception_address, LONG);
            SP-=2;
            fill_bus_write_req(SP, ssw, WORD);
        }
        fill_bus_read_req(ev, BRD_PC_H, LONG);
        iops_q.push_back({.iop = InstNextPrefetch});
        iops_q.push_back({.iop = InstNextPrefetch});
    }

    inline bool is_interrupt_req(BUS& bus){
        return (bus.ipl > ((sreg >> 8) & 0x7));
    }
    inline void interrupt_handle(BUS& bus){
        auto prev_sreg = sreg;
        auto ssw = gen_ssw();
        set_sreg(SupervisorMode, true);
        set_sreg(TraceMode1, false);
        fill_bus_write_req(SP-2, pc & 0xffff, WORD);
        // TODO: IACK
        fill_bus_write_req(SP-6, prev_sreg, WORD);
        fill_bus_write_req(SP-4, (pc >> 16), WORD);
        SP-=6;
        fill_bus_read_req(0x60 + (bus.ipl * 4), BRD_PC_H, LONG);
        iops_q.push_back({.iop = InstNextPrefetch});
        iops_q.push_back({.iop = InstNextPrefetch});
    }

    inline void fill_trap(ExceptionVector ev, unsigned saved_pc){
        iops_q.clear();
        auto prev_sreg = sreg;
        auto ssw = gen_ssw();
        set_sreg(SupervisorMode, true);
        set_sreg(TraceMode1, false);
        SP-=4;
        fill_bus_write_req(SP, saved_pc, LONG);
        SP-=2;
        fill_bus_write_req(SP, prev_sreg, WORD);
        fill_bus_read_req((0x20 + ev) * 4, BRD_PC_H, LONG);
        iops_q.push_back({.iop = InstNextPrefetch});
        iops_q.push_back({.iop = InstNextPrefetch});
    }

    enum AddressMode: unsigned char{
        Unknown,
        DataRegisterDirectMode,
        AddressRegisterDirectMode,
        AddressRegisterIndirectMode,
        AddressRegisterIndirectPostIncMode,
        AddressRegisterIndirectPreDecMode,
        AddressRegisterIndirectDisplacementMode,
        AddressRegisterIndirectIndexMode,
        ProgramCounterIndirectDisplacementMode,
        ProgramCounterIndirectIndexMode,
        AbsoluteShort,
        AbsoluteLong,
        Immediate,
    };

    static AddressMode to_address_mode(unsigned char, bool);

    enum Instruction {
        ABCD,ADD,ADDA,ADDI,ADDQ,ADDX,AND,ANDI,ASL,ASR,ANDItoCCR,
        Bcc,BCHG,BCLR,BRA,BSET,BSR,BTST,
        CHK,CLR,CMP,CMPA,CMPI,CMPM,
        DBcc, DIVS,
        DIVU,
        EOR,EORI,EORItoCCR,EXG,EXT,
        ILLEGAL,

        JMP,JSR,
        LEA,LINK,LSL,LSR,

        MOVE,MOVEA,MOVEtoCCR,MOVEfromSR,MOVEM,MOVEP,MOVEQ,MULS,MULU,
        NBCD,NEG,NEGX,NOP,NOT,
        OR,ORI,ORItoCCR,
        PEA,
        ROL,ROR,ROXL,ROXR,RTR,RTS,

        SBCD,Scc,SUB,SUBA,SUBI,SUBQ,SUBX,SWAP,
        TAS,TRAP,TRAPV,TST,
        UNLK,

//  Supervisor
        ANDItoSR,
        EORItoSR,
        MOVEtoSR,
        MOVEUSP,
        ORItoSR,
        RESET,
        RTE,
        STOP,
    };

    static constexpr std::string_view instructions_str[] = {
            //                        (ADDA) for test
            "ABCD","ADD","ADD","ADDI","ADDQ","ADDX","AND","ANDI","ASL","ASR","ANDI",
            "Bcc","BCHG","BCLR","BRA","BSET","BSR","BTST",
            "CHK","CLR","CMP","CMPA","CMPI","CMPM",
            "DBcc", "DIVS", "DIVU",
            "EOR","EORI","EORI","EXG","EXT",
            "ILLEGAL",
            "JMP", "JSR",
            "LEA", "LINK", "LSL", "LSR",
            //               (MOVEA) for test
            "MOVE", "MOVE","MOVE", "MOVE","MOVEM","MOVEP","MOVEQ","MULS","MULU",
            "NBCD","NEG","NEGX","NOP","NOT",
            "OR","ORI","ORI",
            "PEA",

            "ROL","ROR","ROXL","ROXR","RTR","RTS",
            "SBCD","Scc","SUB","SUBA","SUBI","SUBQ","SUBX","SWAP",
            "TAS","TRAP","TRAPV","TST",
            "UNLK",

             "ANDI", // to SR
             "EORI", // to SR
          "MOVE", // to SR
          "MOVE", // USP
          "ORI", // to SR,

            "RESET",
            "RTE",
              "STOP",
    };

    static constexpr std::string_view bcc_cond_to_str[] = {
            "BRA","BSR","BHI","BLS","BCC","BCS","BNE",
            "BEQ","BVC","BVS","BPL","BMI","BGE","BLT","BGT","BLE"
    };
    static constexpr std::string_view dbcc_cond_to_str[] = {
            "DBT","DBF","DBHI","DBLS","DBCC","DBCS","DBNE",
            "DBEQ","DBVC","DBVS","DBPL","DBMI","DBGE","DBLT","DBGT","DBLE"
    };

    static constexpr Instruction unsized_instructions[] = {
            STOP,RTE,RESET,UNLK,TRAP,TRAPV,RTR,RTS,
            NOP,ILLEGAL, JSR, JMP,
    };

    static constexpr char opsz_c[] = {
           '\0','B','W','\0','L',
    };


    enum BusReadDest: unsigned char {
        BRDOperandA1,
        BRDOperandA2,
        BRDOperandB1,
        BRDOperandB2,

        BRDPrefetchQ,
        // TODO: check L/H
        BRDDataRegisterL_SE,
        BRDAddressRegisterL_SE,
        BRDDataRegisterH,
        BRDDataRegisterL,
        BRDAddressRegisterH,
        BRDAddressRegisterL,

        BRDDataRegisterB0,
        BRDDataRegisterB1,
        BRDDataRegisterB2,
        BRDDataRegisterB3,

        BRDDataRegisterByteL,
        BRDDataRegisterByteH,

        BRD_PC_H,
        BRD_PC_L,

        BRD_SSP_L,
        BRD_SSP_H,
        BRD_SREG,
        BRD_SREG_USER,
    };

    inline FunctionCode to_fc(bool is_prefetched){
        if (is_prefetched)
            return get_sreg(SupervisorMode) ? FC_SUPERVISOR_PROGRAM : FC_USER_PROGRAM;
        else
            return get_sreg(SupervisorMode) ? FC_SUPERVISOR_DATA : FC_USER_DATA;
    }

    enum InternalOp: unsigned char {
        CalcEA_AREG_IndirectSrc,                CalcEA_AREG_IndirectDst,
        CalcEA_AREG_IndirectSrc_Addr,           CalcEA_AREG_IndirectDst_Addr,
        CalcEA_AREG_PostIncSrc,                 CalcEA_AREG_PostIncDst,
        CalcEA_AREG_PostIncSrc_Addr,            CalcEA_AREG_PostIncDst_Addr,
        CalcEA_AREG_PreDecSrc,                  CalcEA_AREG_PreDecDst,
        CalcEA_AREG_PreDecSrc_Addr,             CalcEA_AREG_PreDecDst_Addr,
        CalcEA_AREG_IndirectDispModeSrc,        CalcEA_AREG_IndirectDispModeDst,
        CalcEA_AREG_IndirectDispModeSrc_Addr,   CalcEA_AREG_IndirectDispModeDst_Addr,
        CalcEA_AREG_IndirectIndexModeSrc,       CalcEA_AREG_IndirectIndexModeDst,
        CalcEA_AREG_IndirectIndexModeSrc_Addr,  CalcEA_AREG_IndirectIndexModeDst_Addr,

        CalcEA_PC_IndirectDispModeSrc,          CalcEA_PC_IndirectDispModeDst,
        CalcEA_PC_IndirectDispModeSrc_Addr,     CalcEA_PC_IndirectDispModeDst_Addr,
        CalcEA_PC_IndirectIndexModeSrc,         CalcEA_PC_IndirectIndexModeDst,
        CalcEA_PC_IndirectIndexModeSrc_Addr,    CalcEA_PC_IndirectIndexModeDst_Addr,
        CalcEA_AbsoluteShortSrc,                CalcEA_AbsoluteShortDst,
        CalcEA_AbsoluteShortSrc_Addr,           CalcEA_AbsoluteShortDst_Addr,
        CalcEA_AbsoluteLongSrc,                 CalcEA_AbsoluteLongDst,
        CalcEA_AbsoluteLongSrc_Addr,            CalcEA_AbsoluteLongDst_Addr,
        CalcEA_ImmediateSrc,                    CalcEA_ImmediateDst,
        CalcEA_ImmediateSrc_Addr,               CalcEA_ImmediateDst_Addr, // TODO: check
        // TODO: finish dst
        InstNextPrefetch,
        BusReadReq,
        BusReadWait,
        BusWriteReq,
        BusWriteWait,
        INOP,
        Execute,
    };

    enum OperandType: unsigned char {
        OT_EMPTY,
        OT_EA,
        OT_IMM,
        OT_DREG,
        OT_AREG,
        OT_CCR,
        OT_SR,
        OT_USP,
        OT_LABEL, // TODO: check
        OT_LIST, // TODO: check
    };

    static constexpr std::string_view ot_str[]{
            "OT_EMPTY",
            "OT_EA",
            "OT_IMM",
            "OT_DREG",
            "OT_AREG",
            "OT_CCR",
            "OT_SR",
            "OT_USP",
            "OT_LABEL", // TODO: check
            "OT_LIST",
    };

    void inst_exec_check(BUS&);
    void inst_next_prefetch(BUS&);

    void instant_bus_read_req(unsigned, BusReadDest, OperandSize, BUS&, unsigned char = 0);
    void instant_bus_write_req(unsigned, unsigned, OperandSize, BUS& bus);

    void fill_bus_read_req(unsigned, BusReadDest, OperandSize,unsigned char = 0);
    void fill_bus_read_req_front(unsigned, BusReadDest, OperandSize,unsigned char = 0);
    void fill_bus_write_req(unsigned, unsigned, OperandSize);

    template <std::integral T>
    requires(std::is_same_v<T, unsigned char> || 
             std::is_same_v<T, unsigned short>)
    static unsigned sign_extend_to_l(T v) {
        bool is_word = std::is_same_v<T, unsigned short>;
        return v & (is_word ? 0x8000 : 0x80) ? 
            (is_word ? (0xffff0000 | v) : (0xffffff00 | v)) : v;
    };

    struct IntOperationReq{
        unsigned address{};
        InternalOp iop{};
        BusReadDest brd{};
        unsigned short bus_data{};
        BUS::Mode bus_mode{};
        unsigned char n{};
        OperandSize opsz{};
        bool parallel_run{};
        Instruction i{};
    };

    SimpleDequeT<IntOperationReq, 200> iops_q;

    inline void iop_push_nops(size_t n){
        for (size_t i = 0; i < n; ++i)
            iops_q.push_back({.iop = INOP});
    }

    struct DecodedInfo {
        Instruction i;
        unsigned char r_src{};
        unsigned char r_dst{};

        unsigned char d1_b{};

        unsigned d_l{};
        bool read_dl_h = false;
        unsigned prefetched{};
        unsigned char ea_src{};
        unsigned char ea_dst{};
        bool calc_ea{};
        unsigned char opmode{};
        OperandSize opsz{};
        unsigned sign_bit{};
        unsigned mask{};
        bool l_dst = false;

        bool read_imm{};
        OperandSize imm_sz{};
        bool read_displacement_by_value{};
        bool read_predec_args{}; // todo: check
        bool read_postinc_args{}; // todo: check
        bool read_prefetch{};
        unsigned char i_sz{};
        OperandType src_type{};
        OperandType dst_type{};
        unsigned char ea_reg_src{};
        AddressMode ea_mode_src{};
        unsigned char ea_reg_dst{};
        AddressMode ea_mode_dst{};
        bool sreg_only = false;
        unsigned d16offset = 0;

        bool unknown = false;

        bool ready_src = false;
        bool ready_dst = false;
        bool ea_addr_src = false;
        bool ea_addr_dst = false;


        bool ea_src_calc_skip = false; // TODO: (check ADDX/SUBX case)
        bool ea_dst_calc_skip = false;
    } di;


    void fill_ea(const DecodedInfo& di, bool);
    void fill_prefetch_before_exec(const DecodedInfo&);
    void fill_prefetch_before_ea_calc(AddressMode, OperandSize);

    template <bool is_back>
    void fill_prefetch_after_exec(const DecodedInfo& di){
        #define FILL_PREFETCH(c) if constexpr (c) fill_prefetch_req_back(); else fill_prefetch_req_front();
        #define FILL_PREFETCH_INST(c) if constexpr (c) iops_q.push_back({.iop = InstNextPrefetch}); else iops_q.push_front({.iop = InstNextPrefetch});
        // todo: finish (TRAP, ILLEGAL)
        switch (di.i) {
            case MOVEtoCCR:
            case CMPM:
            case SWAP:
            case EXT:
            case TAS:
            case LEA:
            case MOVEQ:
            case MOVEA:
            case MOVEP:
            case NOP:
            case LINK:
            case UNLK:
            case DIVU:
            case DIVS:
            case TST:
            case ORItoCCR:
            case RESET:{
                FILL_PREFETCH(is_back)
                break;
            }
            case MOVE: {
                if (di.ea_mode_dst != AddressRegisterIndirectPreDecMode){
                    FILL_PREFETCH(is_back)
                }
                break;
            }

            case PEA: {
                if (di.ea_mode_src == AbsoluteShort || di.ea_mode_src == AbsoluteLong){
                    FILL_PREFETCH(is_back)
                }
                break;
            }
            case BRA:
            case BSR:
            case ILLEGAL:
            case JMP:
            case JSR:{
                FILL_PREFETCH_INST(is_back)
                FILL_PREFETCH_INST(is_back)
                break;
            }
            case Bcc: {
                FILL_PREFETCH(is_back)
                if ((is_cond((ConditionCode)di.d1_b))){
                    FILL_PREFETCH(is_back)
                }
                break;
            }
            case DBcc: { // TODO: check <label>
                FILL_PREFETCH_INST(is_back);
                if (!is_cond((ConditionCode) di.d1_b) && sign_extend_to_l((unsigned short) di.d_l) == -1)
                    iop_push_nops(3); // 4 this tick - false prefetch
                else if (sign_extend_to_l((unsigned short)(dregs[di.r_src] & 0xffff)) != -1){
                    FILL_PREFETCH_INST(is_back);
                }
                break;
            }

            case ANDItoSR:
            case EORItoSR:
            case MOVEtoSR:
            case MOVEUSP:
            case ORItoSR:{
                if (!handled_exception){
                    FILL_PREFETCH(is_back)
                }
//                if (!get_sreg(SupervisorMode)){
//                    FILL_PREFETCH(is_back) // exception
//                }
                break;
            }
            // TODO: check
            case EORItoCCR:
            case ANDItoCCR: {
                prefetch_q.clear();
                pc-=2;
                FILL_PREFETCH(is_back)
                FILL_PREFETCH(is_back)
                break;
            }
            case RTE:{
                if (!exception) {
                    prefetch_q.clear();
                    iops_q.push_back({.iop = InstNextPrefetch});
                    iops_q.push_back({.iop = InstNextPrefetch});
                }
                break;
            }
            case TRAPV:{
                if (!exception){
                    iops_q.push_back({.iop = InstNextPrefetch});
                }
                break;
            }
            case RTR:
            case RTS:{
                iops_q.push_back({.iop = InstNextPrefetch});
                iops_q.push_back({.iop = InstNextPrefetch});
                break;
            }
        }
    }

    inline void step(BUS& bus){
        tick(bus);
        bus.tick();
        while(!instruction_finish) {
            tick(bus);
            bus.tick();
        }
    }

    inline unsigned calc_xn(){
        auto pv= read_prefetch_q();
        auto regn = (pv >> 12) & 0x7;
        auto xn = pv & 0x8000 ? aregs[regn] : dregs[regn];
        xn = pv & 0x800 ? xn : sign_extend_to_l((unsigned short)(xn & 0xffff));
        return sign_extend_to_l((unsigned char)(pv & 0xff)) + xn;
    };

    inline void read_displacement() {
        auto sz = di.imm_sz == Unsized ? di.opsz : di.imm_sz;
        iops_q.push_back({.iop = InstNextPrefetch});
        di.d_l = read_prefetch_q();
        if (sz == BYTE){
            di.d_l &= 0xff;
        } else if (sz == LONG){
            di.read_dl_h = true;
            iops_q.push_back({.iop = InstNextPrefetch});
        }
    }

    inline void try_data_and_address_regs_update(const DecodedInfo& di){
        if (di.sreg_only) return;
        auto mask = di.l_dst ? 0xffffffff : di.mask;
        if (di.dst_type == OT_DREG) {
            dregs[di.r_dst] &= ~mask;
            dregs[di.r_dst] |= dst_value;
        } else if (di.dst_type == OT_AREG) {
            aregs[di.r_dst] &= ~mask;
            aregs[di.r_dst] |= dst_value;
        } else if (di.dst_type == OT_EA && di.ea_mode_dst == DataRegisterDirectMode){
            dregs[di.ea_reg_dst] &= ~mask;
            dregs[di.ea_reg_dst] |= dst_value;
        } else if (di.dst_type == OT_EA && di.ea_mode_dst == AddressRegisterDirectMode) {
            aregs[di.ea_reg_dst] &= ~mask;
            aregs[di.ea_reg_dst] |= dst_value;
        }
    }

    inline void fill_predec_args(){
        // TODO: check
        switch (opsz) {
            case BYTE:
            case WORD: {
                fill_bus_read_req(aregs[di.r_dst]-=opsz, BRDOperandA1, opsz);
                fill_bus_read_req(aregs[di.r_src]-=opsz, BRDOperandA2, opsz); // TODO: check
                break;
            }
            case LONG: {
                fill_bus_read_req(aregs[di.r_dst]-=2, BRDOperandA1, WORD);
                fill_bus_read_req(aregs[di.r_dst]-=2, BRDOperandA2, WORD);
                fill_bus_read_req(aregs[di.r_src]-=2, BRDOperandB1, WORD);
                fill_bus_read_req(aregs[di.r_src]-=2, BRDOperandB2, WORD);
                break;
            }
        }
    }


    // TODO: check
    inline void fill_post_inc_args(){
        switch (opsz) {
            case BYTE:
            case WORD: {
                fill_bus_read_req(std::exchange(aregs[di.r_dst], aregs[di.r_dst] + opsz), BRDOperandA1, opsz);
                fill_bus_read_req(std::exchange(aregs[di.r_src], aregs[di.r_src] + opsz), BRDOperandA1, opsz);
                break;
            }
            case LONG: {
                fill_bus_read_req(std::exchange(aregs[di.r_dst], aregs[di.r_dst] + 2), BRDOperandA1, WORD);
                fill_bus_read_req(std::exchange(aregs[di.r_dst], aregs[di.r_dst] + 2), BRDOperandA2, WORD);
                fill_bus_read_req(std::exchange(aregs[di.r_src], aregs[di.r_src] + 2), BRDOperandB1, WORD);
                fill_bus_read_req(std::exchange(aregs[di.r_src], aregs[di.r_src] + 2), BRDOperandB2, WORD);
                break;
            }
        }
    }

    inline void read_displacement_by_value() {
        di.d_l = read_prefetch_q();
        if (di.d_l & 0xff) {
            di.d_l &= 0xff;
            opsz = BYTE;
        }else if (di.d_l) {
            opsz = WORD;
        } else if (!di.d_l) {
            di.d_l |= (read_prefetch_q() << 16);
            opsz = LONG;
        }
    }


    inline void update_mask_n_sign_bit(){
        switch (opsz) {
            case BYTE: di.sign_bit = constants::BYTE_SIGN_BIT;
                       di.mask = constants::BYTE_MASK; break;
            case WORD: di.sign_bit = constants::WORD_SIGN_BIT;
                       di.mask = constants::WORD_MASK; break;
            case LONG: di.sign_bit = constants::LONG_SIGN_BIT;
                       di.mask = constants::LONG_MASK; break;
        }
    };

    static inline unsigned char ea_i_sz(unsigned char val, size_t opsz, bool mode = true){
        switch (to_address_mode(val, mode)) {
            case AddressRegisterIndirectDisplacementMode:
            case AddressRegisterIndirectIndexMode:
            case ProgramCounterIndirectDisplacementMode:
            case ProgramCounterIndirectIndexMode:
            case AbsoluteShort: return 2;
            case AbsoluteLong: return 4;
            case Immediate: return (opsz == LONG ? 4 : 2); // TODO: check
            default: return 0;
        }
    }

    unsigned dst_addr{};
    unsigned src_addr{};
    unsigned dst_value{};
    unsigned char dst_reg_n{};

    unsigned short prefetched{};
    unsigned short operand_a_w1{};
    unsigned short operand_a_w2{};
    unsigned short operand_b_w1{};
    unsigned short operand_b_w2{};

    unsigned operand_a_l{};
    unsigned operand_b_l{};

    inline void operands_a_to_long(){operand_a_l = (((unsigned)operand_a_w2) << 16) | operand_a_w1;}
    inline void operands_b_to_long(){operand_b_l = (((unsigned)operand_b_w2) << 16) | operand_b_w1;}

    void handle_ea(InternalOp, DecodedInfo&, BUS&);

    static DecodedInfo decode(unsigned short);

    void exec(const DecodedInfo& di, BUS& bus);
    void tick(BUS& bus);

    SimpleDequeT<unsigned short, 2> prefetch_q{};

    inline unsigned short read_prefetch_q(){
        auto v = prefetch_q.front();
        prefetch_q.pop_front();
        return v;
    }

    inline void pc_read_to_prefetch_q(auto* base){
        prefetch_q.push_back(read_mem(M68K::WORD, (base + pc)));
        pc+=2;
    }

    inline void fill_prefetch_req_back(){
        fill_bus_read_req(pc, BRDPrefetchQ, WORD);
    }
    inline void fill_prefetch_req_front(){
        fill_bus_read_req_front(pc, BRDPrefetchQ, WORD);
    }
    inline void inst_fill_prefetch_req_front(BUS& bus){
        instant_bus_read_req(pc, BRDPrefetchQ, WORD, bus);
    }


    inline void jump(unsigned addr){
        if (is_bad_address(addr, false, false)) return;
        pc = addr;
        prefetch_q.clear();
    }

    unsigned char calc_exec_cycles(const DecodedInfo& di);
    
    template <bool mr = true>
    static std::pair<SmallString<128>,size_t> ea_to_str(unsigned char ea_val, OperandSize opsz, const auto* mem) {
        auto am = to_address_mode(ea_val, mr);
        // TODO: check
        unsigned char reg_n = mr ?  ea_val & 0x7 : ((ea_val >> 3) & 0x7);
        switch (am) {
            case DataRegisterDirectMode:      return {str_num_template<128>("d&", reg_n),0};
            case AddressRegisterDirectMode:   return {str_num_template<128>("a&", reg_n),0};
            case AddressRegisterIndirectMode: return {str_num_template<128>("(a&)", reg_n), 0};
            case AddressRegisterIndirectPostIncMode: return {str_num_template<128>("(a&)+", reg_n),0};
            case AddressRegisterIndirectPreDecMode:  return {str_num_template<128>("-(a&)", reg_n), 0};
            case AddressRegisterIndirectDisplacementMode:
                return {
                        str_num_template<128,false>("(&,",   sign_extend_to_l((unsigned short)read_mem(WORD, mem)), true) +
                        str_num_template<128>("a&)", reg_n),opsz == LONG ? LONG : WORD
                };
            case AddressRegisterIndirectIndexMode:{
                auto val = (unsigned short)read_mem(WORD, mem);
                OperandSize sz = (val & 0x800) ? LONG : WORD;
                return {str_num_template<128,false>("(&,", sign_extend_to_l((unsigned char)(val & 0xff)), true) + str_num_template<128>("a&,", reg_n) +
                        ((val & 0x8000) ? str_num_template<128>("a&)", ((*mem) >> 12) & 0x7) :
                         str_num_template<128>("d&.", ((*mem) >> 12) & 0x7)) + str_char_template<128>("&)", {opsz_c[sz]}), 2};
            }
            case ProgramCounterIndirectDisplacementMode: {
                return {
                        str_num_template<128,false>("(&,",   sign_extend_to_l((unsigned short)read_mem(WORD, mem)), true) +
                        str_num_template<128>("pc)", reg_n),opsz == LONG ? LONG : WORD
                };
            }
            case ProgramCounterIndirectIndexMode: {
                auto val = (unsigned short)read_mem(WORD, mem);
                OperandSize sz = (val & 0x800) ? LONG : WORD;
                return {str_num_template<128,false>("(&,", sign_extend_to_l((unsigned char)(val & 0xff)), true) + str_num_template<128>("pc,", 0) +
                        ((val & 0x8000) ? str_num_template<128>("a&.", ((*mem) >> 12) & 0x7) :
                         str_num_template<128>("d&.", ((*mem) >> 12) & 0x7)) + str_char_template<128>("&)", {opsz_c[sz]}), 2};
            }
            case AbsoluteShort:  return {str_num_template<128>("#&.W", read_mem(WORD, mem)), 2};
            case AbsoluteLong:  return {str_num_template<128>("#&.L", read_mem(LONG, mem)), 4};
            default:{
                return {str_num_template<128>("#&", read_mem(opsz, mem)), opsz == LONG ? 4 : 2};
            }

        }
    }

    static std::pair<SmallString<128>,size_t> read_operand(const M68K::DecodedInfo &di, unsigned pc, bool src, const auto* mem, auto* base){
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
    };

    template <typename T>
    requires (sizeof(T) == 1)
    static unsigned read_mem(OperandSize sz, const T* mem){
        auto ptr = reinterpret_cast<const unsigned char*>(mem);
        switch (sz) {
            case BYTE: return (*ptr + 1) & 0xff;
            case WORD: return (((*(ptr + 1))) | ((static_cast<unsigned>((*ptr)) << 8)));
            default:
                return (static_cast<unsigned>((*ptr) << 24)) |
                       (static_cast<unsigned>(((*(ptr + 1))) << 16)) |
                       (static_cast<unsigned>(((*(ptr + 2)) << 8))) |
                       *(ptr + 3);
        }
    }

    static constexpr auto get_opcode_str(const M68K::DecodedInfo& di){
        switch (di.i) {
            case Bcc: return bcc_cond_to_str[di.d1_b];
            case DBcc: return dbcc_cond_to_str[di.d1_b];
            default:
                return instructions_str[di.i];
        }
    }

    template <bool lowercase = true>
    static SmallString<128> disassemble(const M68K::DecodedInfo& di, unsigned pc, auto* base) {
        SmallString<128> res{};
        std::string_view i_str = get_opcode_str(di);
        if constexpr (lowercase)
            for (auto c: i_str) res.push_lowercase(c);
        else
            for (auto c: i_str) res.push(c);

        if constexpr (lowercase)  {
            if (!std::any_of(std::begin(unsized_instructions), std::end(unsized_instructions), [i = di.i](auto& el){return el == i;})){
                res.push('.');
                res.push_lowercase(opsz_c[di.opsz]);
            }
        } else {
            if (!std::any_of(std::begin(unsized_instructions), std::end(unsized_instructions),
                             [i = di.i](auto &el) { return el == i; })) {
                res.push('.');
                res.push(opsz_c[di.opsz]);
            }
        }

        if (di.src_type != OT_EMPTY || di.dst_type != OT_EMPTY){
            res.push(' ');
            auto [str, step] = read_operand(di, pc, true, base + pc + 2, base);
            res += str;
            if (di.src_type != OT_EMPTY && di.dst_type != OT_EMPTY) res.push(',');
            res += read_operand(di, pc, false, base + (pc + 2 + step), base).first;
        }
        return res;
    }
};
#endif
