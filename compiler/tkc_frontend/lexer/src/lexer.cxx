#include "lexer.hxx"
#include "file/file.hxx"
#include "sourcepos.hxx"
#include <cctype>
#include <utility>

SourceLocation lexer::currentLocation() const
{
    SourceLocation location;

    location.setFilename(filename);
    location.setLine(line);
    location.setColumn(column);

    return location;
}



char lexer::advance()
{
    if (current >= src.size()) {
        return '\0';
    }

    char c = src[current++];

    if (c == '\r') {
        ++line;
        column = 1;
        previous_was_CR = true;
    }
    else if (c == '\n') {
        if (!previous_was_CR) {
            ++line;
        }

        column = 1;
        previous_was_CR = false;
    }
    else {
        ++column;
        previous_was_CR = false;
    }

    return c;
}


char lexer::peek() {
    if(current >= src.size()) {
        return '\0';
    }

    return src[current];
}

const token* lexer::previous() const {
    for (auto it = tokens.rbegin(); it != tokens.rend(); ++it) {
        if (it->TokenType != tokenType::eof) {
            return &*it;
        }
    }
    return nullptr;
}

bool lexer::check_previous(tokenType type) const {
    const token* prev = previous();
    return prev != nullptr && prev->TokenType == type;
}

bool lexer::check_previous(std::string_view lexeme) const {
    const token* prev = previous();
    return prev != nullptr && prev->lexeme == lexeme;
}

void lexer::skipWhitespace() {
    while (
        current < src.size() &&
        std::isspace(
            static_cast<unsigned char>(peek())
        )
    )
    {
        advance();
    }
}

void lexer::skipcomment() {
    if (peek() != '/' || current + 1 >= src.size() ||
        src[current + 1] != '/')
        return;

    while (peek() != '\n' && peek() != '\0')
        advance();
}



bool lexer::match(char expect) {
     if (current >= src.size()) {
        return false;
    }

    if (peek() != expect) {
        return false;
    }

    advance();
    return true;
}

token lexer::readNumber() {
    bool isFloat = false;

    while(std::isdigit(static_cast<unsigned char>(peek()))) {
        advance();
    }

    if(peek() == '.' &&
       current + 1 < src.size() &&
       std::isdigit(static_cast<unsigned char>(src[current + 1]))) {

        isFloat = true;
        advance();

        while(std::isdigit(static_cast<unsigned char>(peek()))) {
            advance();
        }
    }

    std::string lexeme(
        src.data() + start,
        current - start
    );

    return {
        isFloat ? tokenType::FLOAT_LITERAL : tokenType::INTEGER_LITERAL,
        lexeme
    };
}


void lexer::addToken(tokenType type, std::string value)
{
    tokens.push_back({
        type,
        std::move(value),
        tokenLocation
    });
}



token lexer::readstr()
{
    advance(); // Opening quote

    bool escaped = false;

    while (current < src.size())
    {
        char c = advance();

        if (c == '\n')
        {
            return {
                tokenType::invalid,
                src.substr(start, current - start)
            };
        }

        if (escaped)
        {
            escaped = false;
            continue;
        }

        if (c == '\\')
        {
            escaped = true;
            continue;
        }

        if (c == '"')
        {
            return {
                tokenType::STRING_LITERAL,
                src.substr(start, current - start)
            };
        }
    }

    return {
        tokenType::invalid,
        src.substr(start, current - start)
    };
}



token lexer::readchar()
{
    advance();              //opening '

    bool valid = true;

    if (
        current >= src.size() ||
        peek() == '\n' ||
        peek() == '\''
    )
    {
        valid = false;
    }
    else
    {
        char value = advance();

        if (value == '\\')
        {
            if (
                current >= src.size() ||
                peek() == '\n'
            )
            {
                valid = false;
            }
            else
            {
                char escaped = advance();

                switch (escaped)
                {
                    case '\'':
                    case '\\':
                    case 'n':
                    case 't':
                    case 'r':
                    case '0':
                        break;

                    default:
                        valid = false;
                        break;
                }
            }
        }
    }

    if (!match('\''))
    {
        valid = false;

        // Consume malformed character literal.
        while (
            current < src.size() &&
            peek() != '\n' &&
            peek() != '\''
        )
        {
            advance();
        }

        if (peek() == '\'')
        {
            advance();
        }
    }

    return {
        valid
            ? tokenType::CHAR_LITERAL
            : tokenType::invalid,

        src.substr(start, current - start)
    };
}

std::vector<token> lexer::mainlexer(const std::string& source, std::string source_name)
{
    src = source;
    source_name = filename;
    tokenLocation = currentLocation();

    tokens.clear();

    current = 0;
    start = 0;

    source_location.setColumn(1);
    source_location.setLine(1);

    while (current < src.size())
    {
        start = current;

        // Comments
        if (
            peek() == '/' &&
            current + 1 < src.size() &&
            src[current + 1] == '/'
        )
        {
            skipcomment();
            continue;
        }

        // Whitespace
        if (std::isspace(
            static_cast<unsigned char>(peek())
        ))
        {
            advance();
            skipWhitespace();
            continue;
        }

        // Identifiers and keywords
        if (
            std::isalpha(
                static_cast<unsigned char>(peek())
            ) ||
            peek() == '_'
        )
        {
            token value = readIdentifier();

            addToken(
                value.TokenType,
                std::move(value.lexeme)
            );

            continue;
        }

        // Numbers
        if (
            std::isdigit(
                static_cast<unsigned char>(peek())
            )
        )
        {
            token value = readNumber();

            addToken(
                value.TokenType,
                std::move(value.lexeme)
            );

            continue;
        }

        // Strings
        if (peek() == '"')
        {
            token value = readstr();

            addToken(
                value.TokenType,
                std::move(value.lexeme)
            );

            continue;
        }

        // Character literals
        if (peek() == '\'')
        {
        token value = readchar();

            addToken(
            value.TokenType,
            std::move(value.lexeme)
            );

        continue;
        }

        // Operators and punctuation
        token value = readOperator(peek());

        addToken(
            value.TokenType,
            std::move(value.lexeme)
        );
    }

    addToken(tokenType::eof, "");

    return tokens;
}


std::vector<token> lexer::getFileLexer(const std::string& path) {
    file f;
    std::string source = f.readFile(path);
    return mainlexer(source, path);
}


