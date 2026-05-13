#pragma once

#include "ast.hpp"
#include "cfg_ir.hpp"
#include "stack_frame.hpp"

class CFGGenerator {

public:
    CFGGenerator(){
        current =
            cfg.createBlock("entry");
    }

    CFG& generate_old (
        const std::vector<std::unique_ptr<Stmt>>& stmts
    ){
        for (const auto& stmt: stmts){
            visitStmt(stmt.get());
        }
        return cfg;
    }

    CFG& generate (
        const std::vector<FunctionDecl>& funcs
    ){
        for (const auto& fn: funcs){
            generateFunction(fn);
        }
        return cfg;
    }

    void print(){
        cfg.print();
    }

    CFG& getCFG(){
        return cfg;
    }

private:
    //
    // functions
    //
    void generateFunction(
        const FunctionDecl& fn
    ){
        current = cfg.createBlock(fn.name);

        //allocate param
        for (const auto& param: fn.params){
            frame.allocate(param);
        }

        //body
        for (const auto& stmt: fn.body->statments){
            visitStmt(stmt.get());
        }
    }

    //
    // statments
    //
    void visitStmt(Stmt* stmt){

        //
        // return
        //
        if (auto ret = dynamic_cast<ReturnStmt*>(stmt)){
            std::string value = visitExpr(ret->expr.get());
            current->instructions.push_back({
                IROp::Return,
                "",
                value,
                ""
            });
            current->instructions.back().id = instructionId++;
            return;
        }

        //
        // if
        //
        if (auto ifs = dynamic_cast<IfStmt*>(stmt)){
            generateIf(ifs);
            return;
        }

        //
        // while
        //
        if (auto wh = dynamic_cast<WhileStmt*>(stmt)){
            generateWhile(wh);
            return;
        }

        if (auto var = dynamic_cast<VarDecStmt*>(stmt)){
            generateVarDecl(var);
            return;
        }

        if (auto as = dynamic_cast<AssignStmt*>(stmt)){
            generateAssign(as);
            return;
        }

    }

    void generateIf(IfStmt* ifs){
        std::string cond = visitExpr(ifs->condition.get());

        auto thenBlock = cfg.createBlock(makeLabel("then"));
        auto elseBlock = cfg.createBlock(makeLabel("else"));
        auto mergeBlock = cfg.createBlock(makeLabel("merge"));

        //
        // branch
        //

        current->instructions.push_back({
            IROp::BranchIfZero,
            "",
            cond,
            "",
            thenBlock->name,
            elseBlock->name
        });
        current->instructions.back().id = instructionId++;

        //
        // then
        //
        current = thenBlock;
        
        visitStmt(ifs->thenStmt.get());

        current->instructions.push_back({
            IROp::Jump,
            "",
            "",
            "",
            mergeBlock->name
        });
        current->instructions.back().id = instructionId++;

        //
        // else
        //
        current = elseBlock;

        visitStmt(ifs->elseStmt.get());
        current->instructions.push_back({
            IROp::Jump,
            "",
            "",
            "",
            mergeBlock->name
        });
        current->instructions.back().id = instructionId++;

        //
        // continue
        //
        current = mergeBlock;
    }

    void generateWhile(WhileStmt* wh){
        auto condBlock = cfg.createBlock(makeLabel("while_cond"));
        auto bodyBlock = cfg.createBlock(makeLabel("while_body"));
        auto endBlock = cfg.createBlock(makeLabel("while_end"));

        // jump to cond
        current->instructions.push_back({
            IROp::Jump,
            "",
            "",
            "",
            condBlock->name
        });
        current->instructions.back().id = instructionId++;

        // cond
        current = condBlock;

        std::string cond = visitExpr(wh->condition.get());
        current->instructions.push_back({
            IROp::BranchIfZero,
            "",
            cond,
            "",
            bodyBlock->name,
            endBlock->name
        });
        current->instructions.back().id = instructionId++;

        // body
        current = bodyBlock;

        visitStmt(wh->body.get());
        current->instructions.push_back({
            IROp::Jump,
            "",
            "",
            "",
            endBlock->name
        });
        current->instructions.back().id = instructionId++;
        
        // end block

        current = endBlock;
    }

    void generateVarDecl(VarDecStmt* var){
        int offset = frame.allocate(var->name);

        std::string value = visitExpr(var->initializer.get());

        current->instructions.push_back({
            IROp::Store,
            std::to_string(offset),
            value,
            ""
        });
        current->instructions.back().id = instructionId++;
    }

    void generateAssign(AssignStmt* as){
        int offset = frame.allocate(as->name);

        std::string value = visitExpr(as->value.get());

        current->instructions.push_back({
            IROp::Store,
            std::to_string(offset),
            value,
            ""
        });
        current->instructions.back().id = instructionId++;
    }


    //
    // expressions
    //

    std::string visitExpr(Expr* expr){
        if (auto call = dynamic_cast<CallExpr*>(expr)){
            std::vector<std::string> args;
            
            for (const auto& arg: call->args){
                args.push_back(visitExpr(arg.get()));
            }

            std::string t = temp();

            current->instructions.push_back({
                IROp::Call,
                t,
                "",
                "",
                call->callee,
                "",
                args
            });
            current->instructions.back().id = instructionId++;

            return t;

        }

        if (auto num = dynamic_cast<NumberExpr*>(expr)){
            std::string t = temp();
            current->instructions.push_back({
                IROp::LoadConst,
                t,
                std::to_string(num->value),
                ""
            });
            current->instructions.back().id = instructionId++;
            return t;
        }
        if (auto binEx = dynamic_cast<BinaryExpr*>(expr)){
            std::string left = visitExpr(binEx->left.get());
            std::string right = visitExpr(binEx->right.get());
            
            std::string t = temp();

            IROp op;
            switch(binEx->op){
                case '+':
                    op = IROp::Add;
                    break;
                case '-':
                    op = IROp::Sub;
                    break;
                case '*':
                    op = IROp::Mul;
                    break;
                case '/':
                    op = IROp::Div;
                    break;
                default:
                    throw std::runtime_error(
                        "cfg_gen: Unknown binary operation"
                    );
            }
            current->instructions.push_back({
                op,
                t,
                left,
                right
            });
            current->instructions.back().id = instructionId++;
            return t;
        }
        if (auto cmp = dynamic_cast<CompareExpr*>(expr)){
            std::string left = visitExpr(cmp->left.get());
            std::string right = visitExpr(cmp->right.get());

            std::string t = temp();

            IROp op;

            switch (cmp->op)
            {
            case TokenType::CMP_LESS:
                op = IROp::CmpL;
                break;
            case TokenType::CMP_EQUAL:
                op = IROp::CmpEQ;
                break;
            default:
                throw std::runtime_error(
                    "cfg_gen: Unknown compare operation"
                );
            }
            current->instructions.push_back({
                op,
                t,
                left,
                right
            });
            current->instructions.back().id = instructionId++;
            return t;

        }
        else if(auto var = dynamic_cast<VariableExpr*>(expr)){
            int offset = frame.getOffset(var->name);

            std::string t = temp();

            current->instructions.push_back({
                IROp::Load,
                t,
                std::to_string(offset),
                ""
            });
            current->instructions.back().id = instructionId++;
            return t;
        }
        throw std::runtime_error("Unsupported expression: ");
    }

    //
    // utils
    //
    std::string temp(){
        return "t" + std::to_string(tempCounter++);
    }
    std::string makeLabel(const std::string& prefix){
        return prefix + std::to_string(labelCounter++);

    }

private:
    CFG cfg;

    BasicBlock* current;

    int tempCounter = 0;
    int labelCounter = 0;

    StackFrame frame;

    int instructionId = 0;
};