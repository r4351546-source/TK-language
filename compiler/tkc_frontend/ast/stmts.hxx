#pragma once
#include "exprs.hxx"
#include "../lexer/lexer.hxx"

struct stmt {
    virtual ~stmt() = default;
};

using stmtptr = std::unique_ptr<stmt>;

struct Blockstmt : stmt {
    std::vector<stmtptr> statements;
};

struct Ifstmt : stmt {
    ExprPtr condition;
    stmtptr thenBranch;
    stmtptr elseBranch;
};

struct varDeclStmt /*приклад: int x = 5;*/ : stmt {
    token name;
    typeinfo type;
    ExprPtr initializer;

    bool isconst = false;
    
    bool isHeapAllocated = false;
};

struct whileStmt : stmt/*while(....) {....}*/ {
    ExprPtr condition;
    stmtptr body;
};

struct expressionstmt : stmt {
    ExprPtr expression;
};

struct forStmt : stmt/*for(....) {....}*/ {
    stmtptr initializer;
    ExprPtr condition;
    ExprPtr increment;
    stmtptr body;
};

struct returnstmt : stmt/*return ....;*/ {
    ExprPtr value;
};

struct parameters {
    typeinfo type;
    token name;
};

struct fnstmt : stmt {
    token name;
    typeinfo returnType;
    
    std::vector<parameters> parameters;
    std::vector<stmtptr> body;
};


struct program {
    std::vector<stmtptr> statements;
};