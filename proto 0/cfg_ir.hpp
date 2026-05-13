#pragma once

#include <string>
#include <vector>
#include <memory>
#include <iostream>

enum class IROp {
    LoadConst,

    Add,
    Sub,
    Mul,
    Div,

    Jump,
    BranchIfZero,

    CmpL,
    CmpEQ,

    Load,
    Store,

    Call,
    FunctionBegin,
    FunctionEnd,

    Return
};

struct IRInstruction {
    IROp op;

    std::string dst;

    std::string lhs;
    std::string rhs;

    //
    // for jumps
    //
    std::string target;
    std::string targetFalse;

    std::vector<std::string> args;
    
    int id = -1;
};

struct BasicBlock {
    std::string name;

    std::vector<
        IRInstruction> instructions;
};

class CFG {
public:
    BasicBlock* createBlock(const std::string& name) {
        blocks.push_back(
            std::make_unique<
                BasicBlock>());

        blocks.back()->name = name;
        return blocks.back().get();
    }

    void print() const {
        for (const auto& block: blocks){
            std::cout 
                << block->name
                << "\n";
            
            for (const auto& i : block->instructions){
                printInstructions(i);
            }
            std::cout << '\n';
        }
    }

    std::vector<std::unique_ptr<BasicBlock>>& getBlocks(){
        return blocks;
    }

private:
    void printInstructions(const IRInstruction& i ) const{
        switch(i.op){
            case IROp::LoadConst:
                std::cout
                    << " "
                    << i.dst
                    << " = "
                    << i.lhs
                    << '\n';

                break;
                
            case IROp::Add:
                std::cout
                    << " "
                    << i.dst
                    << " = "
                    << i.lhs
                    << " + "
                    << i.rhs
                    << '\n';
                break;

            case IROp::Sub:
                std::cout
                    << " "
                    << i.dst
                    << " = "
                    << i.lhs
                    << " - "
                    << i.rhs
                    << '\n';
                break;

            case IROp::Mul:
                std::cout
                    << " "
                    << i.dst
                    << " = "
                    << i.lhs
                    << " * "
                    << i.rhs
                    << '\n';
                break;

            case IROp::Div:
                std::cout
                    << " "
                    << i.dst
                    << " = "
                    << i.lhs
                    << " / "
                    << i.rhs
                    << '\n';
                break;
            
            case IROp::Jump:
                std::cout
                    << " jump "
                    << i.target
                    << '\n';
                break;

            case IROp::BranchIfZero:
                std::cout
                    << " brzero "
                    << i.lhs
                    << " "
                    << i.target
                    << " "
                    << i.targetFalse
                    << '\n';
                break;

            case IROp::Return:
                std::cout
                    << " return "
                    << "\n";
                break;
            case IROp::CmpL:
                std::cout
                    << " "
                    << i.dst
                    << " = "
                    << i.lhs
                    << " < "
                    << i.rhs
                    << '\n';
                break;
            case IROp::CmpEQ:
                std::cout
                    << " "
                    << i.dst
                    << " = "
                    << i.lhs
                    << " == "
                    << i.rhs
                    << '\n';
                break;
            case IROp::Store:
                std::cout
                    << " store "
                    << i.lhs
                    << " -> "
                    << i.dst
                    << '\n';
                break;
            case IROp::Load:
                std::cout
                    << " "
                    << i.dst
                    << " = load "
                    << i.lhs
                    << '\n';
                break;
            case IROp::Call:
                std::cout
                    << " call "
                    << i.target
                    << '\n';
                break;
        }
    }

private:
    std::vector<std::unique_ptr<BasicBlock>> blocks;
};