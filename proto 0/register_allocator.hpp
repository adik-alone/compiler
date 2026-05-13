#pragma once

#include "cfg_ir.hpp"

#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <queue>
#include <string>

class RegisterAllocator {

public:
    void analyze(CFG& cfg){
        // assign instructions ids
        int id = 0;

        for (const auto& block: cfg.getBlocks()){
            for (const auto& instr: block->instructions){
                processInstruction(instr, id++);
            }
        }
    }

    // allocate regs
    std::string reg(
        const std::string& temp,
        int currentId
    ) {
        // already assign
        if (mapping.count(temp)){
            return mapping[temp];
        }
        
        // expire dead temps
        expire(currentId);

        // no register left

        if (freeRegs.empty()){
            throw std::runtime_error("RA: spill required");
        }

        // allocate register
        std::string r = freeRegs.front();
        freeRegs.pop();

        mapping[temp] = r;
        active[temp] = ranges[temp];

        return r;
    }

private:

    // lifetime analyze
    void processInstruction(
        const IRInstruction& instr,
        int id
    ) {
        use(instr.dst, id);
        use(instr.lhs, id);
        use(instr.rhs, id);

        for (const auto& arg: instr.args){
            use(arg, id);
        }
    }

    void use(
        const std::string& value,
        int id
    ) {
        if (value.empty()){
            return;
        }

        // temps only
        if (value[0] != 't'){
            return;
        }
        auto& r = ranges[value];

        r.start = std::min(r.start, id);
        r.end = std::max(r.end, id);
    }

    void expire(int currentId){
        std::vector<std::string> dead;
        for (const auto& [temp, range] : active){
            if (range.end < currentId){
                dead.push_back(temp);
            }
        }

        for (const auto& temp: dead){
            freeRegs.push(mapping[temp]);

            active.erase(temp);
        }
    }
    

private:
    struct Range {
        int start = 999999;
        int end = -1;
    };

    // temp -> lifetime

    std::unordered_map<std::string, Range> ranges;

    // active temps
    std::unordered_map<std::string, Range> active;

    // temp -> reg
    std::unordered_map<std::string, std::string> mapping;

    // avaible regs
    std::queue<std::string> freeRegs {
        {
            "t0",
            "t1",
            "t2",
            "t3",
            "t4",
            "t5"
        }
    };
};