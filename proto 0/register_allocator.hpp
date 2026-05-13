#pragma once

#include "cfg_ir.hpp"

#include <algorithm>
#include <limits>
#include <queue>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

class RegisterAllocator {
public:
    explicit RegisterAllocator(const std::vector<std::string>& registers = {
        "t0", "t1", "t2", "t3", "t4", "t5"
    }) {
        setRegisters(registers);
    }

    void setRegisters(const std::vector<std::string>& registers) {
        availableRegisters = registers;
        resetAllocationState();
    }

    void analyze(CFG& cfg) {
        ranges.clear();
        resetAllocationState();

        int id = 0;

        for (const auto& block : cfg.getBlocks()) {
            for (const auto& instr : block->instructions) {
                processInstruction(instr, id++);
            }
        }
    }

    std::string reg(const std::string& temp, int currentId) {
        if (temp.empty() || temp[0] != 't') {
            return temp;
        }

        if (mapping.count(temp)) {
            return mapping[temp];
        }

        expire(currentId);

        if (freeRegs.empty()) {
            throw std::runtime_error("RA: spill required for temporary '" + temp + "'");
        }

        std::string physical = freeRegs.front();
        freeRegs.pop();

        mapping[temp] = physical;
        active[temp] = ranges[temp];

        return physical;
    }

private:
    struct Range {
        int start = std::numeric_limits<int>::max();
        int end = -1;
    };

    void resetAllocationState() {
        mapping.clear();
        active.clear();

        freeRegs = std::queue<std::string>();

        for (const auto& reg : availableRegisters) {
            freeRegs.push(reg);
        }
    }

    void processInstruction(const IRInstruction& instr, int id) {
        use(instr.dst, id);
        use(instr.lhs, id);
        use(instr.rhs, id);

        for (const auto& arg : instr.args) {
            use(arg, id);
        }
    }

    void use(const std::string& value, int id) {
        if (value.empty() || value[0] != 't') {
            return;
        }

        auto& range = ranges[value];
        range.start = std::min(range.start, id);
        range.end = std::max(range.end, id);
    }

    void expire(int currentId) {
        std::vector<std::string> dead;

        for (const auto& [temp, range] : active) {
            if (range.end < currentId) {
                dead.push_back(temp);
            }
        }

        for (const auto& temp : dead) {
            freeRegs.push(mapping[temp]);
            active.erase(temp);
        }
    }

private:
    std::vector<std::string> availableRegisters;

    std::unordered_map<std::string, Range> ranges;
    std::unordered_map<std::string, Range> active;
    std::unordered_map<std::string, std::string> mapping;

    std::queue<std::string> freeRegs;
};