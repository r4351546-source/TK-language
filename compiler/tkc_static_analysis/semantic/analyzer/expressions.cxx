#include "analyzer/analyzer.hxx"

Type analyzer::analyzeExpression(const Expr& expression)
{
    const Type invalid{ typekind::INVALID };

    
    if (const auto* literal =
        dynamic_cast<const LiteralExpr*>(&expression))
    {
        switch (literal->value.TokenType)
        {
            
            case tokenType::STRING_LITERAL:
                return Type{ typekind::STRING };

            case tokenType::INTEGER_LITERAL:
                return Type{ typekind::INTEGER };

            case tokenType::FLOAT_LITERAL:
                return Type{ typekind::FLOAT };

            case tokenType::CHAR_LITERAL:
                return Type{ typekind::CHAR };

            case tokenType::NULLPTR:
                return Type{ typekind::NULLPTR };

            case tokenType::TRUE:
            case tokenType::FALSE:
                return Type{ typekind::BOOL };

            default:
                reportError("unsupported literal type");
                return invalid;
        }
    }

    
    if (const auto* variable =
        dynamic_cast<const VariableExpr*>(&expression))
    {
        const std::string name(variable->name.lexeme);

        symbol* found = symbols.lookup(name);

        if (!found)
        {
            reportError("undefined variable: " + name);
            return invalid;
        }

        if (found->kind == symbolKind::FUNCTION)
        {
            reportError(
                "function cannot be used as a variable: " + name
            );

            return invalid;
        }

        return found->type;
    }

    
    if (const auto* grouping =
        dynamic_cast<const groupingExpr*>(&expression))
    {
        if (!grouping->expression)
        {
            reportError("empty grouping expression");
            return invalid;
        }

        return analyzeExpression(*grouping->expression);
    }



    if (const auto* allocation =
    dynamic_cast<const newExpr*>(&expression))
    {
    if (!allocation->initializer)
    {
        reportError("new expression has no initializer");
        return invalid;
    }

    Type allocatedType = resolvetype(
        allocation->allocatedType
    );

    if (
        allocatedType.kind == typekind::INVALID ||
        allocatedType.kind == typekind::VOID ||
        allocatedType.isRef
    )
    {
        reportError("Invalid allocation type");
        return invalid;
    }

    Type initializerType =
        analyzeExpression(*allocation->initializer);

    if (initializerType.kind == typekind::INVALID)
        return invalid;

    if (!tktype::isCompatible(
        allocatedType,
        initializerType
    ))
    {
        reportError(
            "Allocation initializer type mismatch"
        );

        return invalid;
    }

    return Type::pointerTo(allocatedType);
    }
    
    

    if (const auto* deletion = dynamic_cast<const delExpr*>(&expression))
    {
    if (!deletion->operand)
    {
        reportError("delete expression has no operand");
        return invalid;
    }

    Type operandType =
        analyzeExpression(*deletion->operand);

    if (operandType.kind == typekind::INVALID)
        return invalid;

    // delete nullptr is a no-op.
    if (
        operandType.kind == typekind::NULLPTR &&
        !operandType.isPtr
    )
    {
        return Type{typekind::VOID};
    }

    if (
        !operandType.isPtr ||
        operandType.isRef ||
        !operandType.pointeeType
    )
    {
        reportError(
            "delete requires a pointer operand"
        );

        return invalid;
    }

    return Type{typekind::VOID};
    }



    
    if (const auto* unary =
        dynamic_cast<const UnaryExpr*>(&expression))
    {
        if (!unary->right)
        {
            reportError("unary expression has no operand");
            return invalid;
        }

        Type operand = analyzeExpression(*unary->right);

        if (operand.kind == typekind::INVALID)
            return invalid;

        switch (unary->op.TokenType)
        {
            case tokenType::MINUS:
            {
                if (isNumeric(operand)) {
                    return operand.valueType();
                }
        

                reportError(
                    "Unary '-' requires a numeric operand"
                );

                return invalid;
            }

            case tokenType::NOT:
            {
                if (isBool(operand)) {
                    return Type{ typekind::BOOL };
                }

                reportError(
                    "Logical '!' requires a bool operand"
                );

                return invalid;
            }
            case tokenType::PLUS:
            {
            if (isNumeric(operand))
            return operand.valueType();

            reportError(
                "Unary '+' requires a numeric operand"
            );

                return invalid;
            }

            case tokenType::ref:
            {   
    if (!isLValue(*unary->right))
    {
            reportError(
                "Unary '&' requires an lvalue operand"
            );

            return invalid;
            }

            return Type::pointerTo(
            operand.valueType()
            );
    }

            case tokenType::MULTIPLY:
            {
                
    Type pointerType = operand.valueType();

    if (
        !pointerType.isPtr ||
        !pointerType.pointeeType
    )
    {
        reportError(
            "Dereference requires a pointer operand"
        );

        return invalid;
    }

    Type pointee = *pointerType.pointeeType;

    if (
        pointee.kind == typekind::VOID &&
        !pointee.isPtr
    )
    {
        reportError(
            "Cannot dereference void pointer"
        );

        return invalid;
    }

    return pointee.valueType();
    }

            default:
                reportError("Unknown unary operator");
                return invalid;
        }
    }

    
    if (const auto* binary =
        dynamic_cast<const BinaryExpr*>(&expression))
    {
        if (!binary->left || !binary->right)
        {
            reportError("Binary expression has missing operand");
            return invalid;
        }

        Type left = analyzeExpression(*binary->left);
        Type right = analyzeExpression(*binary->right);

        if (left.kind == typekind::INVALID ||
            right.kind == typekind::INVALID)
        {
            return invalid;
        }

        Type leftValue = left.valueType();
        Type rightValue = right.valueType();

        const bool leftNumeric = isNumeric(leftValue);
        const bool rightNumeric = isNumeric(rightValue);

        switch (binary->op.TokenType)
        {
            
            case tokenType::PLUS:
            case tokenType::MINUS:
            case tokenType::MULTIPLY:
            case tokenType::DIVIDE:
            {
                if (!leftNumeric || !rightNumeric)
                {
                    reportError(
                        "Arithmetic operator requires numeric operands"
                    );

                    return invalid;
                }

                // INTEGER + FLOAT -> FLOAT
                if (left.kind == typekind::FLOAT ||
                    right.kind == typekind::FLOAT)
                {
                    return Type{ typekind::FLOAT };
                }

                return Type{ typekind::INTEGER };
            }

            
            case tokenType::EQUAL:
            case tokenType::NOTEQUAL:
            {
                if (!tktype::isCompatible(left, right) &&
                    !(leftNumeric && rightNumeric))
                {
                    reportError(
                        "Incompatible types in equality comparison"
                    );

                    return invalid;
                }

                return Type{ typekind::BOOL };
            }

            
            case tokenType::LESS:
            case tokenType::GREATER:
            case tokenType::LESSEQUAL:
            case tokenType::GREATEREQUAL:
            {
                if (!leftNumeric || !rightNumeric)
                {
                    reportError(
                        "Comparison requires numeric operands"
                    );

                    return invalid;
                }

                return Type{ typekind::BOOL };
            }

           
            case tokenType::AND:
            case tokenType::OR:
            {
                if (!isBool(left) || !isBool(right))
                {
                    reportError(
                        "Logical operator requires bool operands"
                    );

                    return invalid;
                }

                return Type{ typekind::BOOL };
            }

            default:
                reportError("Unknown binary operator");
                return invalid;
        }
    }

    
    
if (const auto* assignment =
    dynamic_cast<const assignmentExpr*>(&expression))
{
    if (!assignment->target || !assignment->value)
    {
        reportError("Assignment has missing target or value");
        return invalid;
    }

    // Визначаємо тип цілі присвоєння.
    Type targetType = analyzeExpression(*assignment->target).valueType();

    if (targetType.kind == typekind::INVALID)
        return invalid;

    // Перевіряємо const для звичайної змінної.
    const Expr* targetExpr = assignment->target.get();

    // Знімаємо дужки, якщо вони є.
    while (const auto* grouping =
        dynamic_cast<const groupingExpr*>(targetExpr))
    {
        if (!grouping->expression)
            return invalid;

        targetExpr = grouping->expression.get();
    }

    if (const auto* variable =
        dynamic_cast<const VariableExpr*>(targetExpr))
    {
        symbol* found = symbols.lookup(variable->name.lexeme);

        if (!found)
        {
            reportError(
                "Undefined variable: " + variable->name.lexeme
            );
            return invalid;
        }

        if (found->kind == symbolKind::FUNCTION)
        {
            reportError(
                "Cannot assign to a function: " +
                variable->name.lexeme
            );
            return invalid;
        }

        if (found->isconst)
        {
            reportError(
                "Cannot assign to const variable: " +
                variable->name.lexeme
            );
            return invalid;
        }
    }

     Type valueType = analyzeExpression(*assignment->value).valueType();

    if (valueType.kind == typekind::INVALID)
        return invalid;

    switch (assignment->op.TokenType)
    {
        case tokenType::ASSIGN:
        {
            if (!tktype::isCompatible(targetType, valueType))
            {
                reportError("Assignment type mismatch");
                return invalid;
            }

            return targetType;
        }

        case tokenType::PLUSASSIGN:
        case tokenType::MINUSASSIGN:
        case tokenType::MULTIPLYASSIGN:
        case tokenType::DIVIDEASSIGN:
        {
            if (
                !isNumeric(targetType) ||
                !isNumeric(valueType)
            )
            {
                reportError(
                    "Compound assignment requires numeric operands"
                );

                return invalid;
            }

            Type resultType =
                targetType.kind == typekind::FLOAT ||
                valueType.kind == typekind::FLOAT
                ? Type{typekind::FLOAT}
                : Type{typekind::INTEGER};

            if (!tktype::isCompatible(targetType, resultType))
            {
                reportError(
                    "Compound assignment result type mismatch"
                );

                return invalid;
            }

            return targetType;
        }

        default:
            reportError("Unknown assignment operator");
            return invalid;
    }
}

    if (const auto* call =
        dynamic_cast<const callExpr*>(&expression))
    {
        const auto* callee =
            dynamic_cast<const VariableExpr*>(call->callee.get());

        if (!callee)
        {
            reportError(
                "function call requires a function identifier"
            );

            return invalid;
        }

        const std::string name(callee->name.lexeme);

        symbol* function = symbols.lookup(name);

        if (!function)
        {
            reportError("undefined function: " + name);
            return invalid;
        }

        if (function->kind != symbolKind::FUNCTION)
        {
            reportError(
                "called object is not a function: " + name
            );

            return invalid;
        }

        bool valid = true;

        if (call->arguments.size() !=
            function->parameterTypes.size())
        {
            reportError(
                "incorrect number of arguments in call to: " + name
            );

            valid = false;
        }

        const size_t count =
            call->arguments.size() < function->parameterTypes.size()
            ? call->arguments.size()
            : function->parameterTypes.size();

        for (size_t i = 0; i < call->arguments.size(); ++i)
        {
            if (!call->arguments[i])
            {
                reportError("Empty function argument");
                valid = false;
                continue;
            }

            Type argumentType =
                analyzeExpression(*call->arguments[i]);

            if (argumentType.kind == typekind::INVALID)
            {
                valid = false;
                continue;
            }




            if (i < count) {
            const Type parameterType =
            function->parameterTypes[i];

            bool compatible = false;

            if (parameterType.isRef)
            {
            compatible = isLValue(*call->arguments[i]) &&
            tktype::isCompatible(
                parameterType.valueType(),
                argumentType.valueType()
            );
            }
        else {
        compatible = tktype::isCompatible(
            parameterType,
            argumentType
        );
        }

        if (!compatible)
        {
        reportError(
            "function argument type mismatch in: " + name
        );

        valid = false;
        }
        }

        }

        if (!valid)
            return invalid;

        return function->type;
    }
    reportError("unknown expression type");

    return invalid;
}
