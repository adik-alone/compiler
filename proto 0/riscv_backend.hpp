#pragma once

#include "cfg_ir.hpp"
#include "register_allocator.hpp"

#include <iostream>
#include <unordered_map>
#include <string>

class RISCVBackend {

public:

    void generate(CFG& cfg) {

        //
        // text section
        //

        std::cout << ".text\n\n";

        //
        // emit all blocks
        //

        allocator.analyze(cfg);       

        for (const auto& block : cfg.getBlocks()) {

            emitBlock(*block);
        }
    }

private:

    //
    // block emission
    //

    void emitBlock(const BasicBlock& block) {

        //
        // label
        //

        std::cout
            << block.name
            << ":\n";

        //
        // function prologue
        //

        if (isFunctionEntry(block.name)) {

            emitPrologue();
        }

        //
        // instructions
        //

        for (const auto& instr :
             block.instructions) {

            emitInstruction(instr);
        }

        std::cout << '\n';
    }

    //
    // instruction dispatcher
    //

    void emitInstruction(
        const IRInstruction& instr) {

        switch (instr.op) {

            //
            // constants
            //

            case IROp::LoadConst:

                emitLoadConst(instr);

                break;

            //
            // arithmetic
            //

            case IROp::Add:

                emitBinary(
                    "add",
                    instr);

                break;

            case IROp::Sub:

                emitBinary(
                    "sub",
                    instr);

                break;

            case IROp::Mul:

                emitBinary(
                    "mul",
                    instr);

                break;

            case IROp::Div:

                emitBinary(
                    "div",
                    instr);

                break;

            //
            // comparisons
            //

            case IROp::CmpL:

                emitBinary(
                    "slt",
                    instr);

                break;

            case IROp::CmpEQ:

                emitCmpEQ(instr);

                break;

            //
            // memory
            //

            case IROp::Store:

                emitStore(instr);

                break;

            case IROp::Load:

                emitLoad(instr);

                break;

            //
            // control flow
            //

            case IROp::Jump:

                emitJump(instr);

                break;

            case IROp::BranchIfZero:

                emitBranchIfZero(instr);

                break;

            //
            // calls
            //

            case IROp::Call:

                emitCall(instr);

                break;

            //
            // return
            //

            case IROp::Return:

                emitReturn(instr);

                break;

            default:

                throw std::runtime_error(
                    "Unsupported IR instruction");
        }
    }

    //
    // constants
    //

    void emitLoadConst(
        const IRInstruction& instr) {

        std::cout
            << "    li "
            << reg(instr.dst, instr.id) 
            << ", "
            << instr.lhs
            << '\n';
    }

    //
    // arithmetic
    //

    void emitBinary(
        const std::string& op,
        const IRInstruction& instr) {

        std::cout
            << "    "
            << op
            << " "
            << reg(instr.dst, instr.id)
            << ", "
            << reg(instr.lhs)
            << ", "
            << reg(instr.rhs)
            << '\n';
    }

    //
    // comparisons
    //

    //
    // dst = lhs > rhs
    //
    // slt dst, rhs, lhs
    //

    void emitCmpGT(
        const IRInstruction& instr) {

        std::cout
            << "    slt "
            << reg(instr.dst, instr.id)
            << ", "
            << reg(instr.rhs)
            << ", "
            << reg(instr.lhs)
            << '\n';
    }

    //
    // lhs <= rhs
    //
    // !(rhs < lhs)
    //

    void emitCmpLE(
        const IRInstruction& instr) {

        std::string tmp =
            scratch();

        std::cout
            << "    slt "
            << tmp
            << ", "
            << reg(instr.rhs)
            << ", "
            << reg(instr.lhs)
            << '\n';

        std::cout
            << "    seqz "
            << reg(instr.dst, instr.id)
            << ", "
            << tmp
            << '\n';
    }

    //
    // lhs >= rhs
    //
    // !(lhs < rhs)
    //

    void emitCmpGE(
        const IRInstruction& instr) {

        std::string tmp =
            scratch();

        std::cout
            << "    slt "
            << tmp
            << ", "
            << reg(instr.lhs)
            << ", "
            << reg(instr.rhs)
            << '\n';

        std::cout
            << "    seqz "
            << reg(instr.dst, instr.id)
            << ", "
            << tmp
            << '\n';
    }

    //
    // lhs == rhs
    //

    void emitCmpEQ(
        const IRInstruction& instr) {

        std::string tmp =
            scratch();

        std::cout
            << "    sub "
            << tmp
            << ", "
            << reg(instr.lhs)
            << ", "
            << reg(instr.rhs)
            << '\n';

        std::cout
            << "    seqz "
            << reg(instr.dst, instr.id)
            << ", "
            << tmp
            << '\n';
    }

    //
    // lhs != rhs
    //

    void emitCmpNE(
        const IRInstruction& instr) {

        std::string tmp =
            scratch();

        std::cout
            << "    sub "
            << tmp
            << ", "
            << reg(instr.lhs)
            << ", "
            << reg(instr.rhs)
            << '\n';

        std::cout
            << "    snez "
            << reg(instr.dst, instr.id)
            << ", "
            << tmp
            << '\n';
    }

    //
    // memory
    //

    void emitStore(
        const IRInstruction& instr) {

        std::cout
            << "    sw "
            << reg(instr.lhs)
            << ", "
            << instr.dst
            << "(fp)\n";
    }

    void emitLoad(
        const IRInstruction& instr) {

        std::cout
            << "    lw "
            << reg(instr.dst, instr.id)
            << ", "
            << instr.lhs
            << "(fp)\n";
    }

    //
    // control flow
    //

    void emitJump(
        const IRInstruction& instr) {

        std::cout
            << "    j "
            << instr.target
            << '\n';
    }

    //
    // if value == 0
    //      goto false
    // else goto true
    //

    void emitBranchIfZero(
        const IRInstruction& instr) {

        std::cout
            << "    beqz "
            << reg(instr.lhs)
            << ", "
            << instr.targetFalse
            << '\n';

        std::cout
            << "    j "
            << instr.target
            << '\n';
    }

    //
    // function calls
    //

    void emitCall(
        const IRInstruction& instr) {

        //
        // move arguments
        //

        for (size_t i = 0;
             i < instr.args.size();
             ++i) {

            std::cout
                << "    mv a"
                << i
                << ", "
                << reg(instr.args[i])
                << '\n';
        }

        //
        // call
        //

        std::cout
            << "    call "
            << instr.target
            << '\n';

        //
        // return value
        //

        std::cout
            << "    mv "
            << reg(instr.dst, instr.id)
            << ", a0\n";
    }

    //
    // returns
    //

    void emitReturn(
        const IRInstruction& instr) {

        //
        // return value
        //

        std::cout
            << "    mv a0, "
            << reg(instr.lhs)
            << '\n';

        //
        // epilogue
        //

        emitEpilogue();

        //
        // return
        //

        std::cout
            << "    ret\n";
    }

    //
    // function frame
    //

    void emitPrologue() {

        std::cout
            << "    addi sp, sp, -128\n";

        std::cout
            << "    mv fp, sp\n";
    }

    void emitEpilogue() {

        std::cout
            << "    addi sp, sp, 128\n";
    }

    //
    // register allocation
    //
    // naive:
    // 1 temp = 1 register
    //

    std::string reg(
        const std::string& temp
    ) {

        //
        // already assigned
        //

        if (registerMap.count(temp)) {

            return registerMap[temp];
        }

        //
        // allocate new register
        //

        std::string r =
            "t" +
            std::to_string(
                nextRegister++);

        registerMap[temp] = r;

        return r;
    }

    std::string reg(
        const std::string& temp,
        int id
    ){
        // constains / labels

        if (temp.empty()){
            return "";
        }
        if (temp[0] != 't'){
            return temp;
        }
        return allocator.reg(temp, id);
    }

    //
    // scratch register
    //

    std::string scratch() {

        return "t6";
    }

    //
    // simplistic heuristic
    //

    bool isFunctionEntry(
        const std::string& label) {

        return label.find("entry") ==
                   std::string::npos
               &&
               label.find("then") ==
                   std::string::npos
               &&
               label.find("else") ==
                   std::string::npos
               &&
               label.find("while") ==
                   std::string::npos
               &&
               label.find("merge") ==
                   std::string::npos;
    }

private:

    std::unordered_map<
        std::string,
        std::string> registerMap;

    int nextRegister = 0;

    RegisterAllocator allocator;
};