#include "parser.hxx"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using T = tokenType;

// Supply tokens directly so the lexer and source loader are outside this test.
program parse(std::vector<token> input) {
    input.push_back({T::eof, ""});
    return parser(&input).mainparse();
}

void expect(bool condition, const char* message) {
    if (!condition) throw std::logic_error(message);
}

template<class Node, class Base>
const Node& as(const std::unique_ptr<Base>& ptr) {
    const auto* node = dynamic_cast<const Node*>(ptr.get());
    expect(node != nullptr, "unexpected AST node");
    return *node;
}

void variableAndPrecedence() {
    // int n = 1 + 2 * 3;
    auto tree = parse({
        {T::INTEGERTYPE, "int"}, {T::IDENTIFIER, "n"}, {T::ASSIGN, "="},
        {T::INTEGER_LITERAL, "1"}, {T::PLUS, "+"}, {T::INTEGER_LITERAL, "2"},
        {T::MULTIPLY, "*"}, {T::INTEGER_LITERAL, "3"}, {T::semicolon, ";"},
    });
    expect(tree.statements.size() == 1, "one declaration expected");
    const auto& var = as<varDeclStmt>(tree.statements.at(0));
    expect(var.name.lexeme == "n" && var.type.baseType.TokenType == T::INTEGERTYPE, "wrong declaration");
    const auto& sum = as<BinaryExpr>(var.initializer);
    expect(sum.op.TokenType == T::PLUS, "addition must be the root");
    expect(as<LiteralExpr>(sum.left).value.lexeme == "1", "wrong left operand");
    const auto& product = as<BinaryExpr>(sum.right);
    expect(product.op.TokenType == T::MULTIPLY, "multiplication must bind first");
    expect(as<LiteralExpr>(product.left).value.lexeme == "2", "wrong first factor");
    expect(as<LiteralExpr>(product.right).value.lexeme == "3", "wrong second factor");
}

void functionWithNestedCall() {
    // fn int wrap(int n) { if (n) { return f(n, 1); } return 0; }
    auto tree = parse({
        {T::FNTYPE, "fn"}, {T::INTEGERTYPE, "int"}, {T::IDENTIFIER, "wrap"},
        {T::leftparen, "("}, {T::INTEGERTYPE, "int"}, {T::IDENTIFIER, "n"},
        {T::rightparen, ")"}, {T::leftbrace, "{"},
        {T::IF, "if"}, {T::leftparen, "("}, {T::IDENTIFIER, "n"}, {T::rightparen, ")"},
        {T::leftbrace, "{"}, {T::Return, "return"}, {T::IDENTIFIER, "f"},
        {T::leftparen, "("}, {T::IDENTIFIER, "n"}, {T::comma, ","},
        {T::INTEGER_LITERAL, "1"}, {T::rightparen, ")"}, {T::semicolon, ";"}, {T::rightbrace, "}"},
        {T::Return, "return"}, {T::INTEGER_LITERAL, "0"}, {T::semicolon, ";"}, {T::rightbrace, "}"},
    });
    const auto& fn = as<fnstmt>(tree.statements.at(0));
    expect(fn.name.lexeme == "wrap" && fn.parameters.size() == 1, "wrong function signature");
    expect(fn.parameters.at(0).name.lexeme == "n" && fn.body.size() == 2, "wrong parameter or body");
    const auto& branch = as<Ifstmt>(fn.body.at(0));
    expect(!branch.elseBranch && as<VariableExpr>(branch.condition).name.lexeme == "n", "wrong if");
    const auto& block = as<Blockstmt>(branch.thenBranch);
    const auto& call = as<callExpr>(as<returnstmt>(block.statements.at(0)).value);
    expect(as<VariableExpr>(call.callee).name.lexeme == "f", "wrong call target");
    expect(call.arguments.size() == 2, "wrong argument count");
    expect(as<VariableExpr>(call.arguments.at(0)).name.lexeme == "n", "wrong first argument");
    expect(as<LiteralExpr>(call.arguments.at(1)).value.lexeme == "1", "wrong second argument");
    expect(as<LiteralExpr>(as<returnstmt>(fn.body.at(1)).value).value.lexeme == "0", "wrong final return");
}

void allocationForms() {
    // A name after the type starts a declaration. Parentheses start an expression.
    auto tree = parse({
        {T::New, "new"}, {T::INTEGERTYPE, "int"}, {T::IDENTIFIER, "value"},
        {T::ASSIGN, "="}, {T::INTEGER_LITERAL, "42"}, {T::semicolon, ";"},
        {T::New, "new"}, {T::ptr, "ptr"}, {T::INTEGERTYPE, "int"},
        {T::leftparen, "("}, {T::INTEGER_LITERAL, "0"}, {T::rightparen, ")"}, {T::semicolon, ";"},
    });
    const auto& decl = as<varDeclStmt>(tree.statements.at(0));
    expect(decl.isHeapAllocated && decl.type.pointerDepth == 1, "wrong allocation type");
    expect(decl.name.lexeme == "value", "wrong allocation name");
    const auto& expr = as<newExpr>(as<expressionstmt>(tree.statements.at(1)).expression);
    expect(as<LiteralExpr>(expr.initializer).value.lexeme == "0", "wrong initializer");
}

void reject(const std::vector<token>& tokens, const std::string& message) {
    try {
        parse(tokens);
    } catch (const std::runtime_error& error) {
        expect(error.what() == message, "unexpected syntax diagnostic");
        return;
    }
    throw std::logic_error("invalid input was accepted");
}
} // namespace

int main() {
    try {
        expect(parse({}).statements.empty(), "empty program has statements");
        variableAndPrecedence();
        allocationForms();
        functionWithNestedCall();
        reject({{T::INTEGERTYPE, "int"}, {T::semicolon, ";"}}, "unexpected token");
        reject({{T::FNTYPE, "fn"}}, "Expected return type");
        reject({{T::New, "new"}, {T::ptr, "ptr"}}, "Expected type");
        reject({{T::INTEGER_LITERAL, "1"}, {T::PLUS, "+"}}, "Expected expression");
        reject({{T::leftbrace, "{"}}, "unexpected token");
        // There is currently no class token or class AST node.
        reject({{T::IDENTIFIER, "class"}, {T::IDENTIFIER, "Box"}, {T::leftbrace, "{"},
                {T::rightbrace, "}"}}, "unexpected token");
    } catch (const std::exception& error) {
        std::cerr << "Parser test failed: " << error.what() << '\n';
        return 1;
    }
    std::cout << "Parser tests passed\n";
}

