#include <nlohmann/json.hpp>
#include "CPU.hpp"
#include "BUS.hpp"
#include <atomic>
#include <fstream>
#include <thread>
#include <vector>
#include <sstream>
#include <algorithm>
#include <unordered_set>

#define SINGLE_TEST 0

using nj = nlohmann::json;
void clear_mem(const nj& json, BUS& bus){
    for (size_t i = 0, e = json["initial"]["ram"].size(); i != e; ++i)
        bus.m68kmem[json["initial"]["ram"][i][0]] = 0;

    for (size_t i = 0, e = json["final"]["ram"].size(); i != e; ++i){
        bus.m68kmem[json["final"]["ram"][i][0]] = 0;
    }
}

//https://github.com/SingleStepTests/m68000
void set_initial(const nj& json, M68K& cpu, BUS& bus){
    for (size_t i = 0, e = std::size(cpu.dregs); i != e; ++i){
        auto s = str_num_template<3>("d&", i);
        cpu.dregs[i] = json["initial"][s.to_sv()];
    }

    for (size_t i = 0, e = std::size(cpu.aregs); i != e; ++i){
        auto s = str_num_template<3>("a&", i);
        cpu.aregs[i] = json["initial"][s.to_sv()];
    }

    cpu.usp = json["initial"]["usp"];
    cpu.ssp = json["initial"]["ssp"];
    cpu.sreg = json["initial"]["sr"];
    cpu.pc = json["initial"]["pc"];

    cpu.prefetch_q.clear();
    cpu.prefetch_q.push_back(json["initial"]["prefetch"][0]);
    cpu.prefetch_q.push_back(json["initial"]["prefetch"][1]);

    for (size_t i = 0, e = json["initial"]["ram"].size(); i != e; ++i)
        bus.m68kmem[json["initial"]["ram"][i][0]] = json["initial"]["ram"][i][1];

    cpu.was_exception = false;
}

bool cmp(std::string_view sv, auto current, auto expected, auto& ss){
    if (current != expected){
#if 1
        ss  << sv << " current:" << current << " expected:" << expected << '\n';
#endif
        return false;
    }
    return true;
}

bool cmp_final(const nj& json, M68K& cpu, BUS& bus, auto& ss){
#if 1
    if (cpu.was_exception) return true;
#endif

    // DREG
    for (size_t i = 0, e = std::size(cpu.dregs); i != e; ++i){
        auto s = str_num_template<3>("d&", i);
        if (!cmp(s.to_sv(), cpu.dregs[i],  json["final"][s.to_sv()], ss)) return false;
    }

    // AREG
    for (size_t i = 0, e = std::size(cpu.aregs); i != e; ++i){
        auto s = str_num_template<3>("a&", i);
        if (!cmp(s.to_sv(), cpu.aregs[i],  json["final"][s.to_sv()], ss)) return false;
    }

    if (!cmp("usp", cpu.usp , json["final"]["usp"],ss)) return false;
    if (!cmp("ssp", cpu.ssp , json["final"]["ssp"], ss)) return false;
    if (!cmp("sr", cpu.sreg , json["final"]["sr"], ss)) return false;
    if (!cmp("pc", cpu.pc , json["final"]["pc"], ss)) return false;

    for (size_t i = 0, e = json["final"]["ram"].size(); i != e; ++i){
        if (bus.m68kmem[json["final"]["ram"][i][0]] != json["final"]["ram"][i][1]) {

#if 1
            // Ignore PC values for now
            if (cpu.was_exception &&
                    (json["final"]["ram"][i][0] >= ((unsigned)(json["final"]["ssp"]) + 10) ||
                     json["final"]["ram"][i][0] >= ((unsigned)(json["final"]["usp"]) + 10))
            ) continue;
#endif

            ss << "mem error:" << i  << " addr:" << json["final"]["ram"][i][0] << " current:" << (int)bus.m68kmem[json["final"]["ram"][i][0]] <<
            " expected:" <<   json["final"]["ram"][i][1] << " src_type:" <<
            cpu.ot_str[cpu.di.src_type] << " dst_type:" << cpu.ot_str[cpu.di.dst_type] <<'\n';
            return false;
        }
    }
    return true;
}

std::pair<bool, std::string> test_m68k_instruction(std::string_view path, M68K& cpu, BUS& bus){
    std::ifstream f(path);
    if (!f.is_open()) {return {false, "read file error"};}
    std::string raw_json_s;
    nj json = nj::parse(f);
    std::stringstream ss;
    size_t sz = json.size();
    size_t exceptions_count = 0;
    std::unordered_set<M68K::Instruction> iset{};
    for (size_t i = 0; i != sz; ++i){
        set_initial(json[i], cpu, bus);
        cpu.step(bus);
        iset.insert(cpu.di.i);
        exceptions_count += cpu.was_exception;
        if (auto is_ok = cmp_final(json[i], cpu, bus, ss); !is_ok){
            ss << "Failed:" << i << ' ' << cpu.instructions_str[cpu.di.i];
            return {false, ss.str()};
        }
        clear_mem(json[i], bus);
    }

    ss << "OK " << " tests: " << sz << " skip: " << exceptions_count << " Instructions:";
    for (auto el: iset)
        ss << cpu.instructions_str[el] << ' ';
    return {true, ss.str()};
}



std::pair<bool, std::string> test_m68k_instruction_list(std::string_view path, M68K& cpu, BUS& bus, const auto& indexes){
    std::ifstream f(path);
    if (!f.is_open()) {return {false, "read file error"};}
    std::string raw_json_s;
    nj json = nj::parse(f);
    std::stringstream ss;
    size_t sz = json.size();
    size_t exceptions_count = 0;
    std::unordered_set<M68K::Instruction> iset{};
    for (auto i: indexes){
        set_initial(json[i], cpu, bus);
        cpu.step(bus);
        iset.insert(cpu.di.i);
        exceptions_count += cpu.was_exception;
        if (auto is_ok = cmp_final(json[i], cpu, bus, ss); !is_ok){
            ss << "Failed:" << i << ' ' << cpu.instructions_str[cpu.di.i];
            return {false, ss.str()};
        }
        clear_mem(json[i], bus);
    }

    ss << "OK " << " tests: " << sz << " skip: " << exceptions_count << " Instructions:";
    for (auto el: iset)
        ss << cpu.instructions_str[el] << ' ';
    return {true, ss.str()};
}

struct alignas(64) Task {
    std::string info;
    std::string_view path;
    bool accept;
    bool result;
};

struct Tests {
    std::mutex mt;
    std::vector<Task> tasks;
    void add(std::string_view sv){
        tasks.push_back({.path = sv});
    }
    ssize_t get_free_task_i(){
        std::lock_guard lg(mt);
        for (size_t i = 0, e = tasks.size(); i!=e; ++i){
            if (!tasks[i].accept){
                tasks[i].accept = true;
                return (ssize_t)i;
            }
        }
        return -1;
    }
};

void test_worker(Tests& t){
    M68K cpu;
    BUS bus;
    auto task_i = t.get_free_task_i();
    while(task_i != -1){
        auto [ok, str] = test_m68k_instruction(t.tasks[task_i].path,cpu, bus);
        t.tasks[task_i].result = ok;
        t.tasks[task_i].info = std::move(str);
        task_i = t.get_free_task_i();
    }
}

#define TD "/Users/prazd/Desktop/dev/m68000/v1/"
std::string_view t_str[] = {
    TD"NOP.json",
    TD"NOT.b.json", TD"NOT.w.json",TD"NOT.l.json",
    TD"NEG.b.json",  TD"NEG.w.json", TD"NEG.l.json",
    TD"NEGX.b.json", TD"NEGX.w.json", TD"NEGX.l.json",
    TD"CLR.b.json", TD"CLR.w.json", TD"CLR.l.json",
    TD"NBCD.json",
    TD"ABCD.json",
    TD"SBCD.json",
    TD"TST.b.json", TD"TST.w.json", TD"TST.l.json",
    TD"TAS.json",
    TD"CMP.b.json", TD"CMP.w.json", TD"CMP.l.json", //
    TD"CMPA.w.json", TD"CMPA.l.json",
    TD"ROL.b.json", TD"ROL.w.json", TD"ROL.l.json",
    TD"ROR.b.json", TD"ROR.w.json", TD"ROR.l.json",
    TD"ASL.b.json", TD"ASL.w.json", TD"ASL.l.json",
    TD"ASR.b.json", TD"ASR.w.json", TD"ASR.l.json",
    TD"ROXL.b.json", TD"ROXL.w.json", TD"ROXL.l.json",
    TD"ROXR.b.json", TD"ROXR.w.json", TD"ROXR.l.json",
    TD"OR.b.json", TD"OR.w.json", TD"OR.l.json",
    TD"ANDItoCCR.json", TD"EORItoCCR.json",
    TD"AND.b.json",TD"AND.w.json",TD"AND.l.json",
    TD"SWAP.json",
    TD"LSL.b.json", TD"LSL.w.json",  TD"LSL.l.json",
    TD"LSR.b.json", TD"LSR.w.json",  TD"LSR.l.json",
    TD"MOVEA.w.json", TD"MOVEA.l.json",
    TD"SUB.b.json", TD"SUB.w.json", TD"SUB.l.json",
    TD"SUBA.w.json", TD"SUBA.l.json",
    TD"SUBX.b.json", TD"SUBX.w.json", TD"SUBX.l.json",
    TD"ADD.b.json", TD"ADD.w.json", TD"ADD.l.json",
    TD"ADDA.w.json", TD"ADDA.l.json",
    TD"ADDX.b.json", TD"ADDX.w.json", TD"ADDX.l.json",
    TD"PEA.json",
    TD"UNLINK.json", TD"LINK.json",
    TD"EOR.b.json", TD"EOR.w.json", TD"EOR.l.json",
    TD"MULU.json", TD"MULS.json",
    TD"MOVE.b.json", TD"MOVE.w.json", TD"MOVE.l.json",
    TD"MOVEP.w.json", TD"MOVEP.l.json",
    TD"JMP.json", TD"JSR.json",
    TD"Bcc.json", TD"DBcc.json", TD"Scc.json",
    TD"BSR.json",
    TD"RTS.json", TD"RTR.json",
    TD"BCHG.json", TD"BCLR.json", TD"BSET.json",
    TD"EXG.json",
    TD"EXT.w.json", TD"EXT.l.json",
    TD"LEA.json",
    TD"BTST.json",
    TD"MOVEM.w.json", TD"MOVEM.l.json",
    TD"MOVEfromSR.json", TD"MOVEtoCCR.json",
     TD"MOVEtoSR.json", TD"MOVEtoUSP.json", TD"MOVEfromUSP.json",
    TD"ORItoCCR.json", TD"ORItoSR.json", TD"EORItoSR.json", TD"ANDItoSR.json",
    TD"MOVE.q.json",
    TD"DIVU.json", TD"DIVS.json",
    TD"CHK.json",
    TD"TRAP.json", TD"TRAPV.json",
    TD"RTE.json"
};

#define GREEN_TC "\033[32m"
#define RED_TC "\033[31m"
#define WHITE_TC  "\033[39m"

auto diff(const auto& v1, const auto& v2){
    std::vector<std::string> res;
    if (v1.empty()) {
        for (const auto& el: v2) res.emplace_back(std::string(el));
        return res;
    }
    for (const auto& el: v1){
        if (!std::any_of(std::begin(v2), std::end(v2), [el](auto a){return a == el;}))
            res.push_back(el);
    }
    return res;
}

auto file_list(std::string_view sv){
    std::vector<std::string> res;
    auto path = std::filesystem::path(sv);
    for (const auto& e: std::filesystem::directory_iterator(path))
        res.push_back(e.path().string());
    return res;
}

// TODO: mem error:8 addr:5585716 current:201 expected:0 src_type:OT_DREG dst_type:OT_EA Failed:250 MOVEP
// TODO: mem error:11 addr:11802741 current:101 expected:0 src_type:OT_EA dst_type:OT_EA Failed:511 MOVE
// TODO: d4 current:3248816129 expected:3594990973 Failed:0 DIVU
//  sr current:33563 expected:8475 Failed:0 RTR
int main(){
#if 0
    auto fl = file_list("/Users/prazd/Desktop/dev/m68000/v1/");
    auto d = diff(fl, t_str);
    for (auto el: d) std::cout << el << '\n';
    return 0;
#endif

#if !SINGLE_TEST
    Tests tests;
    for (size_t i = 0, e = std::size(t_str); i != e;++i)
        tests.add( t_str[i]);
    std::vector<std::thread> pool;
    for (size_t i = 0; i != 8; ++i)
        pool.emplace_back(test_worker, std::ref(tests));

    for (auto& t: pool)
        t.join();

    for (size_t i = 0, e = tests.tasks.size(); i != e; ++i){
        std::cout << tests.tasks[i].path << ' ' << (tests.tasks[i].result ? GREEN_TC : RED_TC) << tests.tasks[i].info << '\n';
        std::cout << WHITE_TC;
    }
#else
    M68K cpu;
    BUS bus;
    // TODO: finish
#if 1
    auto [_, res] = test_m68k_instruction("/Users/prazd/Desktop/dev/m68000/v1/DIVU.json",cpu, bus);
    std::cout << res;
#else
    auto [_, res] = test_m68k_instruction_list("/Users/prazd/Desktop/dev/m68000/v1/RTE.json",cpu, bus, std::array<int,1>{1});
    std::cout << res;
#endif

#endif
}