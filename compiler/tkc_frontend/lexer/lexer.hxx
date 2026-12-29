#pragma once

#include "tokens.hxx"
#include "sourcepos.hxx"
#include "tkc_global_object_register/global_object_register.hxx"

#include <string_view>
#include <vector>
#include <string>


struct token {
    tokenType TokenType;
    std::string lexeme;
    SourceLocation location;
};


class lexer {
    
    private:


    std::string src;
    std::string filename;

    std::uint32_t line = 1;
    std::uint32_t column = 1;

    bool previous_was_CR = false; // '\r'

    SourceLocation tokenLocation;
    SourceLocation currentLocation() const;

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

    
    std::size_t current = 0;
    std::size_t start = 0;    

    void addToken(tokenType type, std::string value);

    public:
    // Most recently emitted token, or nullptr if none has been emitted yet
    // (a trailing eof token is skipped). The pointer is invalidated by the
    // next mainlexer()/getFileLexer() call.
    const token* previous() const;
    bool check_previous(tokenType type) const;
    bool check_previous(std::string_view lexeme) const;
    std::vector<token> mainlexer(const std::string& source, std::string source_name);
    std::vector<token> getFileLexer(const std::string& path);
   
};
