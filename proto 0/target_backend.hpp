#pragma once

#include "cfg_ir.hpp"
#include "dsl/dsl_ast.hpp"
#include "register_allocator.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

class TargetBackend {
public:
    explicit TargetBackend(ArchitectureDescription architecture)
        : arch(std::move(architecture)) {}

    void generate(CFG& cfg, std::ostream& out = std::cout) {
        RegisterAllocator allocator(arch.tempRegisters());
        allocator.analyze(cfg);

        int linearId = 0;

        for (const auto& block : cfg.getBlocks()) {
            out << block->name << ":\n";

            for (const auto& instr : block->instructions) {
                emitInstruction(instr, linearId++, allocator, out);
            }

            out << "\n";
        }
    }

private:
    void emitInstruction(const IRInstruction& instr,
                         int currentId,
                         RegisterAllocator& allocator,
                         std::ostream& out) {
        if (instr.op == IROp::BranchIfZero) {
            emitMatched(instr, currentId, allocator, out);

            IRInstruction jumpToTrue;
            jumpToTrue.op = IROp::Jump;
            jumpToTrue.target = instr.target;

            emitMatched(jumpToTrue, currentId, allocator, out);
            return;
        }

        if (instr.op == IROp::Call) {
            emitCall(instr, currentId, allocator, out);
            return;
        }

        if (instr.op == IROp::Return) {
            emitReturn(instr, currentId, allocator, out);
            return;
        }

        emitMatched(instr, currentId, allocator, out);
    }

    void emitCall(const IRInstruction& instr,
                  int currentId,
                  RegisterAllocator& allocator,
                  std::ostream& out) {
        if (instr.args.size() > arch.callingConvention.argRegisters.size()) {
            throw std::runtime_error("backend error: stack arguments are not implemented yet");
        }

        for (size_t i = 0; i < instr.args.size(); ++i) {
            std::string src = lowerValue(instr.args[i], currentId, allocator);
            std::string dst = arch.callingConvention.argRegisters[i];

            if (src != dst) {
                emitMove(dst, src, out);
            }
        }

        emitMatched(instr, currentId, allocator, out);

        if (!instr.dst.empty()) {
            std::string dst = lowerValue(instr.dst, currentId, allocator);
            std::string src = arch.callingConvention.returnRegister;

            if (dst != src) {
                emitMove(dst, src, out);
            }
        }
    }

    void emitReturn(const IRInstruction& instr,
                    int currentId,
                    RegisterAllocator& allocator,
                    std::ostream& out) {
        if (!instr.lhs.empty()) {
            std::string src = lowerValue(instr.lhs, currentId, allocator);
            std::string dst = arch.callingConvention.returnRegister;

            if (src != dst) {
                emitMove(dst, src, out);
            }
        }

        if (arch.hasInstruction("RET")) {
            emitByInstructionName("RET", {}, out);
        } else {
            out << "    ret\n";
        }
    }

    void emitMatched(const IRInstruction& instr,
                     int currentId,
                     RegisterAllocator& allocator,
                     std::ostream& out) {
        const std::string opName = irOpName(instr.op);
        const MatchRule& rule = arch.getRule(opName);
        const InstructionInfo& instruction = arch.getInstruction(rule.instruction);

        std::vector<std::string> actuals;

        for (const auto& mappedName : rule.operandMapping) {
            actuals.push_back(
                resolveMappedOperand(mappedName, instr, currentId, allocator)
            );
        }

        emitConcreteInstruction(instruction, actuals, out);
    }

    void emitMove(const std::string& dst, const std::string& src, std::ostream& out) {
        if (arch.hasInstruction("MV")) {
            emitByInstructionName("MV", {dst, src}, out);
            return;
        }

        if (arch.hasInstruction("MOVE")) {
            emitByInstructionName("MOVE", {dst, src}, out);
            return;
        }

        throw std::runtime_error(
            "backend error: function calls/returns require instruction 'MV' or 'MOVE'"
        );
    }

    void emitByInstructionName(const std::string& instructionName,
                               const std::vector<std::string>& actuals,
                               std::ostream& out) {
        emitConcreteInstruction(arch.getInstruction(instructionName), actuals, out);
    }

    void emitConcreteInstruction(const InstructionInfo& instruction,
                                 const std::vector<std::string>& actuals,
                                 std::ostream& out) {
        if (instruction.operands.size() != actuals.size()) {
            throw std::runtime_error(
                "backend error: instruction '" + instruction.name +
                "' expects " + std::to_string(instruction.operands.size()) +
                " operands, got " + std::to_string(actuals.size())
            );
        }

        std::unordered_map<std::string, std::string> values;

        for (size_t i = 0; i < instruction.operands.size(); ++i) {
            values[instruction.operands[i]] = actuals[i];
        }

        for (const auto& templ : instruction.templates) {
            out << "    " << substitute(templ, values) << "\n";
        }
    }

    std::string resolveMappedOperand(const std::string& name,
                                     const IRInstruction& instr,
                                     int currentId,
                                     RegisterAllocator& allocator) {
        if (name == "dst") {
            return lowerValue(instr.dst, currentId, allocator);
        }

        if (name == "lhs") {
            return lowerValue(instr.lhs, currentId, allocator);
        }

        if (name == "rhs") {
            return lowerValue(instr.rhs, currentId, allocator);
        }

        if (name == "target") {
            return instr.target;
        }

        if (name == "targetFalse") {
            return instr.targetFalse;
        }

        if (arch.hasRegister(name)) {
            return name;
        }

        throw std::runtime_error("backend error: unknown mapped operand '" + name + "'");
    }

    std::string lowerValue(const std::string& value,
                           int currentId,
                           RegisterAllocator& allocator) {
        if (value.empty()) {
            return value;
        }

        if (value[0] == 't') {
            return allocator.reg(value, currentId);
        }

        return value;
    }

    std::string substitute(const std::string& templ,
                           const std::unordered_map<std::string, std::string>& values) {
        std::string result;

        for (size_t i = 0; i < templ.size(); ++i) {
            if (templ[i] != '{') {
                result.push_back(templ[i]);
                continue;
            }

            size_t end = templ.find('}', i + 1);

            if (end == std::string::npos) {
                throw std::runtime_error("backend error: unclosed placeholder in template");
            }

            std::string key = templ.substr(i + 1, end - i - 1);

            auto it = values.find(key);
            if (it == values.end()) {
                throw std::runtime_error(
                    "backend error: no value for placeholder '{" + key + "}'"
                );
            }

            result += it->second;
            i = end;
        }

        return result;
    }

    std::string irOpName(IROp op) const {
        switch (op) {
            case IROp::LoadConst:
                return "LoadConst";

            case IROp::Add:
                return "Add";

            case IROp::Sub:
                return "Sub";

            case IROp::Mul:
                return "Mul";

            case IROp::Div:
                return "Div";

            case IROp::Jump:
                return "Jump";

            case IROp::BranchIfZero:
                return "BranchIfZero";

            case IROp::CmpL:
                return "CmpL";

            case IROp::CmpEQ:
                return "CmpEQ";

            case IROp::Load:
                return "Load";

            case IROp::Store:
                return "Store";

            case IROp::Call:
                return "Call";

            case IROp::Return:
                return "Return";

            case IROp::FunctionBegin:
                return "FunctionBegin";

            case IROp::FunctionEnd:
                return "FunctionEnd";
        }

        throw std::runtime_error("backend error: unknown IR operation");
    }

private:
    ArchitectureDescription arch;
};