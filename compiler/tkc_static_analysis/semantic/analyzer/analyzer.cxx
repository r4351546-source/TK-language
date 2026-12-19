#include "analyzer.hxx"
#include <iostream>

void analyzer::reportError(const std::string& message)
{
    std::cerr << "Semantic error: " << message << std::endl;
    errorCount++;
}

bool analyzer::isLValue(
    const Expr& expression
) const
{
    if (dynamic_cast<const VariableExpr*>(&expression))
        return true;

    if (const auto* unary =
        dynamic_cast<const UnaryExpr*>(&expression))
    {
        return unary->op.TokenType == tokenType::MULTIPLY;
    }

    if (const auto* grouping =
        dynamic_cast<const groupingExpr*>(&expression))
    {
        return grouping->expression &&
               isLValue(*grouping->expression);
    }

    return false;
}



bool analyzer::isBool(Type type) const
{
    type = type.valueType();

    return !type.isPtr &&
           !type.isRef &&
           type.kind == typekind::BOOL;
}


bool analyzer::isVoid(Type type) const
{
    return type.kind == typekind::VOID &&
           !type.isPtr &&
           !type.isRef;
}


bool analyzer::isNumeric(Type type) const
{
    type = type.valueType();

    return !type.isPtr &&
           !type.isRef &&
           (
               type.kind == typekind::INTEGER ||
               type.kind == typekind::FLOAT
           );
}

bool analyzer::analyzeFunction(const fnstmt& function)
{
    bool valid = true;

    const std::string name(function.name.lexeme);

    
    Type returnType = resolvetype(function.returnType);

    if (returnType.kind == typekind::INVALID)
    {
        reportError(
            "Unknown return type in function: " + name
        );

        return false;
    }

    
    if (symbols.lookupcurrent(name))
    {
        reportError(
            "Function already declared: " + name
        );

        return false;
    }

    
    std::vector<Type> parameterTypes;

    for (const auto& parameter : function.parameters)
    {
        Type parameterType = resolvetype(parameter.type);

        if (parameterType.kind == typekind::INVALID ||
        isVoid(parameterType)
        )
        {
            reportError(
                "Invalid parameter type in function: " + name
            );

            valid = false;
            continue;
        }

        parameterTypes.push_back(parameterType);
    }

    
    if (!valid)
        return false;

    
    symbol functionSymbol(
        name,
        returnType,
        parameterTypes
    );

    if (!symbols.declare(functionSymbol))
    {
        reportError(
            "Failed to declare function: " + name
        );

        return false;
    }

    
    Type previousReturnType = currentReturnType;
    bool previousInsideFunction = insideFunction;

    currentReturnType = returnType;
    insideFunction = true;

    
    symbols.enterscope();

    
    for (const auto& parameter : function.parameters)
    {
        const std::string parameterName(
            parameter.name.lexeme
        );

        Type parameterType = resolvetype(parameter.type);

        if (symbols.lookupcurrent(parameterName))
        {
            reportError(
                "Duplicate parameter: " + parameterName
            );

            valid = false;
            continue;
        }

        symbol parameterSymbol(
            parameterName,
            symbolKind::PARAMETER,
            parameterType
        );

        if (!symbols.declare(parameterSymbol))
        {
            reportError(
                "failed to declare parameter: " + parameterName
            );

            valid = false;
        }
    }

    
    for (const auto& statement : function.body)
    {
        if (!statement)
        {
            reportError(
                "null statement in function: " + name
            );

            valid = false;
            continue;
        }

        if (!analyzeStatement(*statement)){
            valid = false;
        }
    }

        if (!isVoid(returnType))
        {
        bool definitelyReturns = false;

    for (const auto& statement : function.body)
    {
        if (
            statement &&
            statementAlwaysReturns(*statement)
        )
        {
            definitelyReturns = true;
            break;
        }
    }

    if (!definitelyReturns)
    {
        reportError(
            "Non-void function may finish without returning: " +
            name
        );

        valid = false;
    }
    }
    
    symbols.exitscope();

    
    currentReturnType = previousReturnType;
    insideFunction = previousInsideFunction;

    return valid;
}




Type analyzer::resolvetype(const typeinfo& type)
{
    Type result;

    switch (type.baseType.TokenType)
    {
        case tokenType::INTEGERTYPE:
            result = Type{typekind::INTEGER};
            break;

        case tokenType::FLOATTYPE:
            result = Type{typekind::FLOAT};
            break;

        case tokenType::CHARTYPE:
            result = Type{typekind::CHAR};
            break;

        case tokenType::BOOLTYPE:
            result = Type{typekind::BOOL};
            break;

        case tokenType::VOIDTYPE:
            result = Type{typekind::VOID};
            break;

        default:
            return Type{typekind::INVALID};
    }

    for (unsigned i = 0; i < type.pointerDepth; ++i) {
        result = Type::pointerTo(result);
    }

    if (type.isref) {
        result = Type::referenceTo(result);
    }

    if (result.isRef && !result.isValidReference()) {
    return Type{typekind::INVALID};
    }

    return result;
}



bool analyzer::entryPoint(const program& ast)
{
    const fnstmt* mainFunction = nullptr;

    // шукаємо main серед глобальних оголошень.
    for (const auto& statement : ast.statements)
    {
        if (!statement)
            continue;

        const auto* function =
            dynamic_cast<const fnstmt*>(statement.get());

        if (!function)
            continue;

        if (function->name.lexeme != "main")
            continue;

        //Перевіряємо, чи не оголошено main повторно.
        if (mainFunction != nullptr)
        {
            reportError("Multiple entry points found");
            return false;
        }

        mainFunction = function;
    }

    //main обов'язково має існувати.
    if (!mainFunction)
    {
        reportError("Entry point 'main' not found");
        return false;
    }

    //oтримуємо семантичний тип повернення
    Type returnType = resolvetype(mainFunction->returnType);

    //main повинна повертати саме int а не int* чи int&
    if (returnType.kind != typekind::INTEGER ||
        returnType.isPtr ||
        returnType.isRef)
    {
        reportError("Entry point must return int");
        return false;
    }

    //main не повинна мати параметрів
    if (!mainFunction->parameters.empty())
    {
        reportError("Entry point cannot have parameters");
        return false;
    }

    return true;
}


bool analyzer::mainanalyzer(const program& ast)
{
    symbols = smbTable{};

    currentReturnType = Type{ typekind::INVALID };
    insideFunction = false;
    loopDepth = 0;
    errorCount = 0;

    bool valid = true;

    for (const auto& statement : ast.statements)
    {
        if (!statement)
        {
            reportError("Null statement in program");
            valid = false;
            continue;
        }

        if (!analyzeStatement(*statement))
        {
            valid = false;
        }
    }

    if (!entryPoint(ast))
    {
        valid = false;
    }

    return valid && errorCount == 0;
}



bool analyzer::statementAlwaysReturns(
    const stmt& statement
) const
{
    if (
        dynamic_cast<const returnstmt*>(&statement)
    )
    {
        return true;
    }

    if (
        const auto* block =
            dynamic_cast<const Blockstmt*>(&statement)
    )
    {
        for (const auto& child : block->statements)
        {
            if (
                child &&
                statementAlwaysReturns(*child)
            )
            {
                return true;
            }
        }

        return false;
    }

    if (
        const auto* ifNode =
            dynamic_cast<const Ifstmt*>(&statement)
    )
    {
        if (!ifNode->thenBranch || !ifNode->elseBranch)
        {
            return false;
        }

        return
            statementAlwaysReturns(*ifNode->thenBranch) &&
            statementAlwaysReturns(*ifNode->elseBranch);
    }

    return false;
}

