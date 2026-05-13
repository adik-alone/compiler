#pragma once

#include <memory>
#include <string>
#include <vector>

//
//  Expressions
//

struct Expr {
    virtual ~Expr() = default;
};

struct NumberExpr: Expr {
    int value;

    explicit NumberExpr(int value)
        : value(value) {}
};

struct VariableExpr: Expr {
    std::string name;

    explicit VariableExpr(const std::string& name): name(name) {}
};

struct BinaryExpr : Expr {
    char op;
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;

    BinaryExpr(
        char op,
        std::unique_ptr<Expr> left,
        std::unique_ptr<Expr> right)
        : op(op)
        , left(std::move(left))
        , right(std::move(right)) {}
};

struct CompareExpr: Expr {
    TokenType op;

    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;

    CompareExpr(
        TokenType op,
        std::unique_ptr<Expr> left,
        std::unique_ptr<Expr> right
    )
    : op(op)
    , left(std::move(left))
    , right(std::move(right))
    {}
};

struct CallExpr: Expr {
    std::string callee;

    std::vector<std::unique_ptr<Expr>> args;

    CallExpr(
        const std::string& callee
    ) : callee(callee) {}
};

//
//  Statments
//

struct Stmt {
    virtual ~Stmt() = default;
};

struct ReturnStmt: Stmt {
    std::unique_ptr<Expr> expr;

    explicit ReturnStmt(
        std::unique_ptr<Expr> expr
    ): expr(std::move(expr)) {}
};

struct VarDecStmt: Stmt {
    std::string name;

    std::unique_ptr<Expr> initializer;

    VarDecStmt(std::string name
            , std::unique_ptr<Expr> init
    ): name(name), initializer(std::move(init)) {}
};

struct AssignStmt: Stmt {
    std::string name;

    std::unique_ptr<Expr> value;

    AssignStmt (const std::string& name, std::unique_ptr<Expr> value)
        : name(name), value(std::move(value)) {}
};

struct BlockStmt: Stmt {
    std::vector<std::unique_ptr<Stmt>> statments;
};

struct IfStmt: Stmt {
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Stmt> thenStmt;
    std::unique_ptr<Stmt> elseStmt;

    IfStmt(
        std::unique_ptr<Expr> condition,
        std::unique_ptr<Stmt> thenStmt,
        std::unique_ptr<Stmt> elseStmt
    )
    : condition(std::move(condition))
    , thenStmt(std::move(thenStmt))
    , elseStmt(std::move(elseStmt)) 
    {}
};


struct WhileStmt: Stmt {
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Stmt> body;

    WhileStmt(
        std::unique_ptr<Expr> condition,
        std::unique_ptr<Stmt> body
    )
    : condition(std::move(condition))
    , body(std::move(body))
    {}
};



//
// Functions
//

struct FunctionDecl {
    std::string name;
    std::vector<std::string> params;
    std::unique_ptr<BlockStmt> body;
};