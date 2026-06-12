#include "lexer.h"

#include <cctype>
#include <stdexcept>
#include <string>

namespace itmo_script {

Token::Token(TokenType t, const std::string& lex, int line)
    : type(t), text(lex), line(line) {}

std::vector<Token> Lexer::tokenize(const std::string& input)
{
    std::vector<Token> tokens;
    int line = 1;        
    bool inString = false;
    char quoteChar = 0;
    size_t i = 0;     
    while (i < input.size()) {
        char c = input[i];
        if (std::isspace(static_cast<unsigned char>(c))) {
            if (c == '\n') 
                ++line;
            ++i;
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(c)) ||
            (c == '.' && i + 1 < input.size() &&
            std::isdigit(static_cast<unsigned char>(input[i + 1]))))
        {
            size_t start = i;
            bool seenDot = false;
            if (input[i] == '.') {
                seenDot = true;
                ++i;
            }
            while (i < input.size() &&
                  (std::isdigit(static_cast<unsigned char>(input[i])) ||
                   (!seenDot && input[i] == '.')))
            {
                if (input[i] == '.')
                    seenDot = true;
                ++i;
            }
            if (i < input.size() && (input[i] == 'e' || input[i] == 'E')) {
                ++i;
                if (i < input.size() && (input[i] == '+' || input[i] == '-')) 
                    ++i;
                if (i >= input.size() ||
                    !std::isdigit(static_cast<unsigned char>(input[i])))
                    throw std::runtime_error(
                        "Invalid exponent in number at line " + std::to_string(line));
                while (i < input.size() &&
                       std::isdigit(static_cast<unsigned char>(input[i])))
                    ++i;
            }

            tokens.emplace_back(TokenType::NUMBER, input.substr(start, i - start), line);
            continue;
        }
        if (!inString && (c == '"' || c == '\'')) {
            inString   = true;
            quoteChar  = c;
            const char quote = c;   
            ++i;         
            std::string value;

            while (i < input.size()) {
                char cc = input[i];
                if (cc == quoteChar) {
                    ++i;
                    inString = false;
                    break;
                 }
                if (cc == '\\' && i + 1 < input.size()) {
                    char esc = input[i + 1];
                    switch (esc) {
                        case '"':  value += '"';  break;
                        case '\'': value += '\''; break;
                        case '\\': value += '\\'; break;
                        case 'n':  value += '\n'; break;
                        case 't':  value += '\t'; break;
                        default:   value += esc;  break;  
                    }
                    i += 2;
                    continue;
                }
                if (cc == '\n') ++line;

                value += cc;
                ++i;
            }

            if (i > input.size())
                throw std::runtime_error(
                    "Unterminated string literal at line " + std::to_string(line));

            tokens.emplace_back(TokenType::STRING_LITERAL, value, line);
            continue;
        }
        if (!inString && c == '/' && i + 1 < input.size() && input[i + 1] == '/') {
            i += 2;
            while (i < input.size() && input[i] != '\n') ++i;
            continue;
        }

        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            size_t start = i;
            while (i < input.size() &&
                  (std::isalnum(static_cast<unsigned char>(input[i])) || input[i] == '_'))
                ++i;

            const std::string word = input.substr(start, i - start);
            if      (word == "true")      tokens.emplace_back(TokenType::TRUE,      word, line);
            else if (word == "false")     tokens.emplace_back(TokenType::FALSE,     word, line);
            else if (word == "nil")       tokens.emplace_back(TokenType::NIL,       word, line);
            else if (word == "if")        tokens.emplace_back(TokenType::IF,        word, line);
            else if (word == "then")      tokens.emplace_back(TokenType::THEN,      word, line);
            else if (word == "else")      tokens.emplace_back(TokenType::ELSE,      word, line);
            else if (word == "elseif")    tokens.emplace_back(TokenType::ELSEIF,    word, line);
            else if (word == "end")       tokens.emplace_back(TokenType::END,       word, line);
            else if (word == "while")     tokens.emplace_back(TokenType::WHILE,     word, line);
            else if (word == "for")       tokens.emplace_back(TokenType::FOR,       word, line);
            else if (word == "in")        tokens.emplace_back(TokenType::IN,        word, line);
            else if (word == "do")        tokens.emplace_back(TokenType::DO,        word, line);
            else if (word == "function")  tokens.emplace_back(TokenType::FUNCTION,  word, line);
            else if (word == "return")    tokens.emplace_back(TokenType::RETURN,    word, line);
            else if (word == "break")     tokens.emplace_back(TokenType::BREAK,     word, line);
            else if (word == "continue")  tokens.emplace_back(TokenType::CONTINUE,  word, line);
            else if (word == "and")       tokens.emplace_back(TokenType::AND,       word, line);
            else if (word == "or")        tokens.emplace_back(TokenType::OR,        word, line);
            else if (word == "not")       tokens.emplace_back(TokenType::NOT,       word, line);
            else                          tokens.emplace_back(TokenType::IDENT,     word, line);
            continue;
        }
        switch (c) {
            case '+':
                if (i + 1 < input.size() && input[i + 1] == '=') {
                    tokens.emplace_back(TokenType::PLUS_ASSIGN, "+=", line);
                    i += 2;
                } else {
                    tokens.emplace_back(TokenType::PLUS, "+", line);
                    i += 1;
                }
                break;

            case '-':
                if (i + 1 < input.size() && input[i + 1] == '=') {
                    tokens.emplace_back(TokenType::MINUS_ASSIGN, "-=", line);
                    i += 2;
                } else {
                    tokens.emplace_back(TokenType::MINUS, "-", line);
                    i += 1;
                }
                break;

            case '*':
                if (i + 1 < input.size() && input[i + 1] == '=') {
                    tokens.emplace_back(TokenType::STAR_ASSIGN, "*=", line);
                    i += 2;
                } else {
                    tokens.emplace_back(TokenType::STAR, "*", line);
                    i += 1;
                }
                break;

            case '/':
                if (i + 1 < input.size() && input[i + 1] == '=') {
                    tokens.emplace_back(TokenType::SLASH_ASSIGN, "/=", line);
                    i += 2;
                } else {
                    tokens.emplace_back(TokenType::SLASH, "/", line);
                    i += 1;
                }
                break;

            case '%':
                if (i + 1 < input.size() && input[i + 1] == '=') {
                    tokens.emplace_back(TokenType::PERCENT_ASSIGN, "%=", line);
                    i += 2;
                } else {
                    tokens.emplace_back(TokenType::PERCENT, "%", line);
                    i += 1;
                }
                break;

            case '^':
                if (i + 1 < input.size() && input[i + 1] == '=') {
                    tokens.emplace_back(TokenType::CARET_ASSIGN, "^=", line);
                    i += 2;
                } else {
                    tokens.emplace_back(TokenType::CARET, "^", line);
                    i += 1;
                }
                break;

            case '=':
                if (i + 1 < input.size() && input[i + 1] == '=') {
                    tokens.emplace_back(TokenType::EQEQ, "==", line);
                    i += 2;
                } else {
                    tokens.emplace_back(TokenType::ASSIGN, "=", line);
                    i += 1;
                }
                break;

            case '!':
                if (i + 1 < input.size() && input[i + 1] == '=') {
                    tokens.emplace_back(TokenType::NEQ, "!=", line);
                    i += 2;
                } else {
                    throw std::runtime_error(
                        "Unexpected character '!' at line " + std::to_string(line));
                }
                break;

            case '<':
                if (i + 1 < input.size() && input[i + 1] == '=') {
                    tokens.emplace_back(TokenType::LE, "<=", line);
                    i += 2;
                } else {
                    tokens.emplace_back(TokenType::LT, "<", line);
                    i += 1;
                }
                break;

            case '>':
                if (i + 1 < input.size() && input[i + 1] == '=') {
                    tokens.emplace_back(TokenType::GE, ">=", line);
                    i += 2;
                } else {
                    tokens.emplace_back(TokenType::GT, ">", line);
                    i += 1;
                }
                break;

            case '[':
                tokens.emplace_back(TokenType::LBRACKET, "[", line);
                i += 1;
                break;
            case ']':
                tokens.emplace_back(TokenType::RBRACKET, "]", line);
                i += 1;
                break;
            case '(':
                tokens.emplace_back(TokenType::LPAREN, "(", line);
                i += 1;
                break;
            case ')':
                tokens.emplace_back(TokenType::RPAREN, ")", line);
                i += 1;
                break;
            case ',':
                tokens.emplace_back(TokenType::COMMA, ",", line);
                i += 1;
                break;
            case ':':
                tokens.emplace_back(TokenType::COLON, ":", line);
                i += 1;
                break;
            default:
                throw std::runtime_error(
                    std::string("Unexpected character '") + c +
                    "' at line " + std::to_string(line));
        }

    }
    tokens.emplace_back(TokenType::END_OF_FILE, "", line);
    return tokens;
}
} 