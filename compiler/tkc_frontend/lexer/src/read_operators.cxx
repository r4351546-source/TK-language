#include "lexer.hxx"
#include <cctype>

token lexer::readOperator(char op) {

    op = advance();

    switch(op) {

        // Assignment operators
        case '=':
            if(peek() == '=') {
                advance();
                return {tokenType::EQUAL, 
                    std::string(src.data() + start, current - start)};
            }
            return {tokenType::ASSIGN,
                std::string(src.data() + start, current - start)};

        case '+':
            if(peek() == '=') {
                advance();
                return {tokenType::PLUSASSIGN,
                    std::string(src.data() + start, current - start)};
            }
            return {tokenType::PLUS,
                std::string(src.data() + start, current - start)};

        case '-':
            if(peek() == '=') {
                advance();
                return {tokenType::MINUSASSIGN,
                    std::string(src.data() + start, current - start)};
            }
            return {tokenType::MINUS,
                std::string(src.data() + start, current - start)};

        case '*':
            if(peek() == '=') {
                advance();
                return {tokenType::MULTIPLYASSIGN,
                    std::string(src.data() + start, current - start)};
            }
            return {tokenType::MULTIPLY,
                std::string(src.data() + start, current - start)};

        case '/':
            if(peek() == '=') {
                advance();
                return {tokenType::DIVIDEASSIGN,
                    std::string(src.data() + start, current - start)};
            }
            return {tokenType::DIVIDE,
                std::string(src.data() + start, current - start)};

        // Comparison operators
        case '!':
            if(peek() == '=') {
                advance();
                return {tokenType::NOTEQUAL,
                    std::string(src.data() + start, current - start)};
            }
            return {tokenType::NOT,
                std::string(src.data() + start, current - start)};
            break;

        case '<':
            if(peek() == '=') {
                advance();
                return {tokenType::LESSEQUAL,
                    std::string(src.data() + start, current - start)};
            }
            return {tokenType::LESS,
                std::string(src.data() + start, current - start)};

        case '>':
            if(peek() == '=') {
                advance();
                return {tokenType::GREATEREQUAL,
                    std::string(src.data() + start, current - start)};
            }
            return {tokenType::GREATER,
                std::string(src.data() + start, current - start)};

        // Punctuation
        case ';':
            return {tokenType::semicolon,
                std::string(src.data() + start, current - start)};
        
        case ':':
            if (match(':')) {
                return {tokenType::scope,
                    std::string(src.data() + start, current - start)};
            }
            break;

        case ',':
            return {tokenType::comma,
                std::string(src.data() + start, current - start)};
                
        case '(':
            return {tokenType::leftparen,
                std::string(src.data() + start, current - start)};

        case ')':
            return {tokenType::rightparen,
                std::string(src.data() + start, current - start)};

        case '{':
            return {tokenType::leftbrace,
                std::string(src.data() + start, current - start)};

        case '}':
            return {tokenType::rightbrace,
                std::string(src.data() + start, current - start)};
        
        case '&':
            if (match('&')) {
            return {tokenType::AND, "&&"};
            }
            return {tokenType::ref,
                std::string(src.data() + start, current - start)
            };

        case '|':
            if (match('|')) {
            return {tokenType::OR, "||"};
            }
            break;
    }

    return {tokenType::invalid,
        std::string(src.data() + start, current - start)};
}


