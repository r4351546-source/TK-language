/*
 * compiler/parser/ast.hxx
 */
#pragma once
#include "../lexer/lexer.hxx"
#include <memory>

struct Expr {
    virtual ~Expr() = default;
};

using ExprPtr = std::unique_ptr<Expr>;

struct LiteralExpr : Expr {
    token value;
};

struct VariableExpr : Expr {
    ExprPtr target;
    token name;
};

struct BinaryExpr : Expr {
    ExprPtr left;
    token op;
    ExprPtr right;
};

struct UnaryExpr : Expr {
    token op;
    ExprPtr right;
};

struct groupingExpr : Expr {
    ExprPtr expression;
};

struct assignmentExpr : Expr {
    ExprPtr target;
    token op;
    ExprPtr value;
};

struct typeinfo {
    token baseType;

    unsigned pointerDepth = 0;
    bool isref = false;
};
struct callExpr : Expr {
    ExprPtr callee;
    std::vector<ExprPtr> arguments;
};

struct newExpr : Expr {
    typeinfo allocatedType;
    ExprPtr initializer;
};

struct delExpr : Expr {
    ExprPtr operand;
};



