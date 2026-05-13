#pragma once

#include "lexer.hpp"
#include "ast.hpp"
#include "symbol_table.hpp"

#include <stdexcept>
#include <iostream>

class Parser {
private:
    const std::vector<Token>& tokens;
    size_t position = 0;
    SymbolTable symbols;

public: 
    explicit Parser(const std::vector<Token>& tokens)
        : tokens(tokens) {}
    std::unique_ptr<Expr> parse() {
        return expression();
    }
    
    std::vector<std::unique_ptr<Stmt>> parseProgram_old(){
        std::vector<std::unique_ptr<Stmt>> stmts;

        while(peek().type != 
                TokenType::END_OF_FILE){
                    stmts.push_back(statment());
                }
        return stmts;
    }

    std::vector<FunctionDecl> parseProgram(){
        // std::cout << "here\n";
        std::vector<FunctionDecl> funcs;

        while (peek().type != TokenType::END_OF_FILE){
            funcs.push_back(parseFunction());
        }
        return funcs;
    }

private:
    // 
    // STMT
    //

    std::unique_ptr<Stmt> statment(){
        //block
        if (match(TokenType::LBRACE)){
            // std::cout << "block\n";
            return block();
        }

        //branch statment
        if (match(TokenType::IF)){

            consume(TokenType::LPAREN);
            auto condition = comparison();
            consume (TokenType::RPAREN);


            auto thenStmt = statment();
            std::unique_ptr<Stmt> elseStmt;

            if (match(TokenType::ELSE)){
                elseStmt = statment();
            }

            return std::make_unique<IfStmt>(
                std::move(condition),
                std::move(thenStmt),
                std::move(elseStmt)
            );
        }

        //return 
        if (match(TokenType::RETURN)){
            auto expr = expression();

            consume(TokenType::SEMICOLON);

            return std::make_unique<ReturnStmt>(std::move(expr));
        }

        // int x = ...
        if (match(TokenType::INT)){
            Token name = consume(TokenType::IDENTIFIER);

            symbols.declare(name.text);

            consume(TokenType::EQUAL);

            auto init = expression();

            consume(TokenType::SEMICOLON);

            return std::make_unique<VarDecStmt>(name.text, std::move(init));
        }

        //x = ...
        if (peek().type == TokenType::IDENTIFIER){
            // std::cout << "assign \n";
            Token name = advance();

            symbols.require(name.text);

            consume(TokenType::EQUAL);

            auto value = expression();

            consume(TokenType::SEMICOLON);

            return std::make_unique<AssignStmt>(name.text, std::move(value));
        }

        //while (cond) { body }
        if (match(TokenType::WHILE)){

            consume(TokenType::LPAREN);
            auto cond = comparison();
            consume(TokenType::RPAREN);

            auto body = statment();

            return std::make_unique<WhileStmt>(
                std::move(cond),
                std::move(body)
            );

        }

        throw std::runtime_error(
            "Unknown statment"
        );
    }

    std::unique_ptr<Expr> expression(){
        return comparison();
    }

    std::unique_ptr<Expr> comparison(){
        auto left = additive();
        while (true){
            TokenType op;
            if (match(TokenType::CMP_LESS)){
                op = TokenType::CMP_LESS;
            }
            else if (match(TokenType::CMP_EQUAL)){
                op = TokenType::CMP_EQUAL;
            }
            else {
                break;
            }

            auto right = additive();

            left = std::make_unique<CompareExpr>(
                op,
                std::move(left),
                std::move(right)
            );
        }

        return left;
    }


    std::unique_ptr<Expr> additive(){
        auto left = term();
        
        while (true){
            if (match(TokenType::PLUS)){
                auto right = term();

                left = std::make_unique<BinaryExpr> (
                    '+',
                    std::move(left),
                    std::move(right));
            }
            else if(match(TokenType::MINUS)){
                auto right = term();

                left = std::make_unique<BinaryExpr> (
                    '-',
                    std::move(left),
                    std::move(right));
            }
            else{
                break;
            }
        }

       return left;
    }

    std::unique_ptr<Expr> term(){
        auto left = factor();

        while(true) {
            if (match(TokenType::STAR)){
                auto right = factor();

                left = std::make_unique<BinaryExpr>(
                    '*',
                    std::move(left),
                    std::move(right)
                );
            }
            else if (match(TokenType::SLASH)){
                auto right = factor();

                left = std::make_unique<BinaryExpr>(
                    '/',
                    std::move(left),
                    std::move(right)
                );
            }
            else{
                break;
            }
        }
        return left;
    }

    std::unique_ptr<Expr> factor(){
        //number
        if (match(TokenType::NUMBER)){
            const auto& token = tokens[position - 1];
            return std::make_unique<NumberExpr>(
                std::stoi(token.text)
            );
        }

        //variable
        if (match(TokenType::IDENTIFIER)){

            const auto& token = tokens[position - 1];

            symbols.require(token.text);

            if (match(TokenType::LPAREN)){
                auto call = std::make_unique<CallExpr>(token.text);

                if (peek().type != TokenType::RPAREN){
                    while(true){
                        call->args.push_back(expression());

                        if (!match(TokenType::COMMA))
                            break;
                    }
                }
                consume(TokenType::RPAREN);

                return call;
            }

            symbols.require(token.text);

            return std::make_unique<VariableExpr> (token.text);
        }

        // (expr)
        if (match(TokenType::LPAREN)){
            auto expr = expression();

            consume(TokenType::RPAREN);

            return expr;
        }
        throw std::runtime_error(" 1 Unexpected token ");
    }

    FunctionDecl parseFunction(){
        // consume(TokenType::DEF);
        consume(TokenType::INT);

        Token name = consume(TokenType::IDENTIFIER);

        consume(TokenType::LPAREN);

        std::vector<std::string> params;

        if (peek().type != TokenType::RPAREN){
            while(true){
                consume(TokenType::INT);
                Token param = consume(TokenType::IDENTIFIER);
                params.push_back(param.text);
                symbols.declare(param.text);

                if (!match(TokenType::COMMA)){
                    break;
                }
            }
        }

        consume(TokenType::RPAREN);

        auto body = std::unique_ptr<BlockStmt>(
            static_cast<BlockStmt*>(
                statment().release()
            )
        );

        // auto body = std::make_unique<BlockStmt>(static_cast<BlockStmt*>(statment().release()));

        symbols.declare(name.text);

        // auto body = block();

        return {
            name.text,
            std::move(params),
            std::move(body)
        };
    }



private:
    const Token& peek(){
        return tokens[position];
    }

    const Token& advance(){
        return tokens[position++];
    }

    bool match(TokenType type){
        if (peek().type == type){
            advance();
            return true;
        }
        return false;
    }

    Token consume(TokenType type){
        if (peek().type != type){
            throw std::runtime_error(
                " 2 Unexpected token: " + peek().text + " on position : "
                 + std::to_string(peek().pos) 
                //  + "\n"
                //  + "waited: "
            );
        }
        return advance();
    }

    std::unique_ptr<BlockStmt> block(){
        auto block = std::make_unique<BlockStmt>();

        // 
        // new scope
        //

        symbols.pushScope();
        while(peek().type != TokenType::RBRACE){
            block->statments.push_back(statment());
        }
        consume(TokenType::RBRACE);

        //
        // leave scope
        //

        symbols.popScope();
        return block;
    }
};