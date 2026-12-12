#pragma once
#include "lexer/tokens.hxx"
#include <string_view>
#include <vector>
#include <string>


struct token {
    tokenType TokenType;
    std::string lexeme;
    
};


class lexer {
    
    private:
    
    std::string src;
    std::vector<token> tokens;
    char advance(); //переміщує на наступний символ
    char peek();    //дивиться на символ без переміщення
    void skipWhitespace(); 
    void skipcomment();
    bool match(char expect);
    token readIdentifier();
    token readNumber();
    token readOperator(char op);
    token readstr();
    token readchar();

    int line = 1;
    int column = 1;
    std::size_t current = 0;
    std::size_t start = 0;    

    void addToken(tokenType type, std::string value);

    public:
    std::vector<token> mainlexer(const std::string& source);
    std::vector<token> getFileLexer(const std::string& path);
   
};
