#pragma once
#include <string>
#include <vector>

namespace itmo_script {
enum class TokenType {
    END_OF_FILE,
    NUMBER, STRING_LITERAL, TRUE, FALSE, NIL,
    IDENT,
    DO, ELSEIF, 
    IF, THEN, ELSE, END, WHILE, FOR, IN, FUNCTION, RETURN, BREAK, CONTINUE,
    AND, OR, NOT,
    PLUS, MINUS, STAR, SLASH, PERCENT, CARET,
    EQEQ, NEQ, LT, GT, LE, GE,
    ASSIGN, PLUS_ASSIGN, MINUS_ASSIGN, STAR_ASSIGN, SLASH_ASSIGN, PERCENT_ASSIGN, CARET_ASSIGN,
    LBRACKET, RBRACKET, LPAREN, RPAREN, COMMA, COLON,
    NEWLINE
};
struct Token {
    TokenType type;
    std::string text;
    int line;
    Token(TokenType type, const std::string& text, int line);
};
class Lexer {
public:
    std::vector<Token> tokenize(const std::string& input);
};
} 
