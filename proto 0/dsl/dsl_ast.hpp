#pragma once

#include <algorithm>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

struct RegisterInfo {
    std::string name;
    std::vector<std::string> roles;

    bool hasRole(const std::string& role) const {
        return std::find(roles.begin(), roles.end(), role) != roles.end();
    }
};

struct InstructionInfo {
    std::string name;
    std::vector<std::string> operands;
    std::vector<std::string> templates;
};

struct MatchRule {
    std::string irOp;
    std::string instruction;
    std::vector<std::string> operandMapping;
};

struct CallingConvention {
    std::vector<std::string> argRegisters;
    std::string returnRegister;
    std::string stackPointer;
    std::string returnAddress;
};

struct ArchitectureDescription {
    std::string name;
    int wordSize = 8;

    std::vector<std::string> registerOrder;
    std::unordered_map<std::string, RegisterInfo> registers;
    std::unordered_map<std::string, InstructionInfo> instructions;
    std::unordered_map<std::string, MatchRule> rules;
    CallingConvention callingConvention;

    bool hasRegister(const std::string& name) const {
        return registers.find(name) != registers.end();
    }

    bool hasInstruction(const std::string& name) const {
        return instructions.find(name) != instructions.end();
    }

    const RegisterInfo& getRegister(const std::string& name) const {
        auto it = registers.find(name);
        if (it == registers.end()) {
            throw std::runtime_error("architecture: unknown register '" + name + "'");
        }
        return it->second;
    }

    const InstructionInfo& getInstruction(const std::string& name) const {
        auto it = instructions.find(name);
        if (it == instructions.end()) {
            throw std::runtime_error("architecture: unknown instruction '" + name + "'");
        }
        return it->second;
    }

    const MatchRule& getRule(const std::string& irOp) const {
        auto it = rules.find(irOp);
        if (it == rules.end()) {
            throw std::runtime_error("backend error: no match rule for IR operation " + irOp);
        }
        return it->second;
    }

    std::vector<std::string> registersWithRole(const std::string& role) const {
        std::vector<std::string> result;

        for (const auto& name : registerOrder) {
            const auto& info = registers.at(name);
            if (info.hasRole(role)) {
                result.push_back(name);
            }
        }

        return result;
    }

    std::vector<std::string> tempRegisters() const {
        return registersWithRole("temp");
    }
};