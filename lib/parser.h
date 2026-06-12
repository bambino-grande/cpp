#pragma once
#include <vector>
#include <memory>
#include "lexer.h"
#include "ast.h"

namespace itmo_script {

class Parser{
public:
    explicit Parser(const std::vector<Token>& tokens);
    std::vector<std::unique_ptr<Stmt>> parseProgram();

private:
    const std::vector<Token>& tokens;
    std::size_t pos;
    bool match(TokenType type);
    bool check(TokenType type) const;
    const Token& peek() const;
    const Token& previous() const;
    const Token& advance();
    bool isAtEnd() const;
    void consume(TokenType t, const char* msg);

    std::unique_ptr<Stmt> parseStatement();
    std::unique_ptr<Stmt> parseIf();
    std::unique_ptr<Stmt> parseWhile();
    std::unique_ptr<Stmt> parseFor();
    std::unique_ptr<Stmt> parseReturn();
    std::unique_ptr<Stmt> parseBreak();
    std::unique_ptr<Stmt> parseContinue();
    std::unique_ptr<Expr> parseExpression();
    std::unique_ptr<Expr> parseOr();
    std::unique_ptr<Expr> parseAnd();
    std::unique_ptr<FunctionExpr> parseFunctionLiteral();
    std::unique_ptr<Expr> parseEquality();
    std::unique_ptr<Expr> parseComparison();
    std::unique_ptr<Expr> parseAdd();
    std::unique_ptr<Expr> parseMul();
    std::unique_ptr<Expr> parsePower();
    std::unique_ptr<Expr> parseUnary();
    std::unique_ptr<Expr> parseCallOrIndex();
    std::unique_ptr<Expr> parsePrimary();
    std::unique_ptr<Stmt> parseFunctionDecl();
};
}