#include "lexer.hxx"
#include <cctype>

token lexer::readIdentifier() {
    while(
        std::isalnum(static_cast<unsigned char>(peek())) || 
        peek() == '_' 
    ) {
        advance();
    }
    std::string lexeme(
        src.data() + start, current - start
    );
    tokenType type = tokenType::IDENTIFIER;
    if(lexeme == "if") {
        type = tokenType::IF;
    }
    else if(lexeme == "for") {
        type = tokenType::FOR;
    }
    else if(lexeme == "else") {
        type = tokenType::ELSE;
    }
    else if (lexeme == "nullptr") {
    type = tokenType::NULLPTR;
    }
    else if(lexeme == "while") {
        type = tokenType::WHILE;
    }
    else if(lexeme == "int") {
        type = tokenType::INTEGERTYPE;
    }
    else if(lexeme == "const") {
        type = tokenType::Const;
    }
    else if(lexeme == "char") {
        type = tokenType::CHARTYPE;
    }
    else if(lexeme == "float") {
        type = tokenType::FLOATTYPE;
    }
    else if(lexeme == "return") {
        type = tokenType::Return;
    }
    else if(lexeme == "bool") {
        type = tokenType::BOOLTYPE;
    }
    else if(lexeme == "fn") {
        type = tokenType::FNTYPE;
    }
    else if (lexeme == "void") {
    type = tokenType::VOIDTYPE;
    }
    else if (lexeme == "true") {
        type = tokenType::TRUE;
    }
    else if (lexeme == "false") {
        type = tokenType::FALSE;
    }
    else if (lexeme == "use") {
        type = tokenType::USE;
    }
    else if (lexeme == "inc") { 
        type = tokenType::INC;
    }
    else if(lexeme == "ptr") {
        type = tokenType::ptr;
    }
    else if(lexeme == "new") {
        type = tokenType::New;
    }
    else if(lexeme == "delete") {
        type = tokenType::Delete;
    }
    else if(lexeme == "mut") {
        type = tokenType::mut;
    }
    
        return {type, lexeme};
}


