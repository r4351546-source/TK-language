#include "analyzer/analyzer.hxx"


bool analyzer::analyzeVariable(
    const varDeclStmt& variable
)
{
    const std::string name(variable.name.lexeme);

    if (name.empty())
    {
        reportError("Variable has no name");
        return false;
    }

    Type variableType = resolvetype(variable.type);

    if (variableType.kind == typekind::INVALID)
    {
        reportError("Invalid type for variable: " + name);
        return false;
    }

    if (
        variableType.kind == typekind::VOID &&
        !variableType.isPtr &&
        !variableType.isRef
    )
    {
        reportError("Variable cannot have void type: " + name);
        return false;
    }

    if (symbols.lookupcurrent(name))
    {
        reportError("Variable already declared: " + name);
        return false;
    }

    if (variable.isconst && !variable.initializer)
    {
        reportError(
            "Const variable requires an initializer: " + name
        );

        return false;
    }

    if (variableType.isRef && !variable.initializer) {
    reportError(
        "Reference variable requires an initializer: " + name
    );

    return false;
    }



    if (variable.isHeapAllocated)
    {
        if (
            !variableType.isPtr ||
            !variableType.pointeeType
        )
        {
            reportError(
                "Heap variable must have a pointer type: " + name
            );

            return false;
        }

        if (!variable.initializer)
        {
            reportError(
                "Heap allocation requires an initializer: " + name
            );

            return false;
        }

        Type allocatedType = *variableType.pointeeType;

        if (
            allocatedType.kind == typekind::VOID &&
            !allocatedType.isPtr
        )
        {
            reportError(
                "Cannot allocate an object of type void"
            );

            return false;
        }

        Type initializerType =
            analyzeExpression(*variable.initializer);

        if (initializerType.kind == typekind::INVALID)
            return false;

        if (!tktype::isCompatible(
            allocatedType,
            initializerType
        ))
        {
            reportError(
                "Heap initializer type mismatch: " + name
            );

            return false;
        }
    }
    else if (variable.initializer) {
    
    if (variableType.isRef)
    {
        if (!isLValue(*variable.initializer))
        {
            reportError(
                "Reference must bind to an lvalue: " + name
            );

            const Expr* target = variable.initializer.get();

while (const auto* grouping =
    dynamic_cast<const groupingExpr*>(target))
{
    if (!grouping->expression)
        return false;

    target = grouping->expression.get();
}

if (const auto* targetVariable =
    dynamic_cast<const VariableExpr*>(target))
{
    symbol* targetSymbol =
        symbols.lookup(targetVariable->name.lexeme);

    if (!targetSymbol)
    {
        reportError(
            "Reference target does not exist"
        );

        return false;
    }

    size_t targetLifetime =
        targetSymbol->type.isRef
            ? targetSymbol->referentScopeDepth
            : targetSymbol->scopeDepth;

    if (targetLifetime >
        symbols.currentScopeDepth())
    {
        reportError(
            "Reference cannot outlive its target: " + name
        );

        return false;
    }

            //передаєм lifetime через reference alias
            //cаме тому ланцюжки int& b = a тоже перевіряються
        }
            return false;
        }
    }

    Type initializerType =
        analyzeExpression(*variable.initializer);

    if (initializerType.kind == typekind::INVALID)
        return false;

    
    Type expectedType = variableType.valueType();
    Type actualType = initializerType.valueType();

    if (!tktype::isCompatible(expectedType, actualType))
    {
        reportError(
            "Variable initialization type mismatch: expected " +
            tktype::typeToString(expectedType) +
            ", got " +
            tktype::typeToString(actualType)
        );

        return false;
    }
    }
    symbol variableSymbol(
        name,
        symbolKind::VARIABLE,
        variableType,
        variable.isconst
    );

    if (variableType.isRef)
    {
    const Expr* target =
        variable.initializer.get();

    while (const auto* grouping =
        dynamic_cast<const groupingExpr*>(target))
    {
        target = grouping->expression.get();
    }

    if (const auto* targetVariable =
        dynamic_cast<const VariableExpr*>(target))
    {
        symbol* targetSymbol =
            symbols.lookup(targetVariable->name.lexeme);

        if (targetSymbol)
        {
            variableSymbol.referentScopeDepth =
                targetSymbol->type.isRef
                    ? targetSymbol->referentScopeDepth
                    : targetSymbol->scopeDepth;
        }
    }
    }

    if (!symbols.declare(variableSymbol))
    {
        reportError(
            "Failed to declare variable: " + name
        );

        return false;
    }

    return true;
}
