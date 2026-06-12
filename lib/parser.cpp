#include "parser.h"
#include "ast.h"      
#include "environment.h"
#include <stdexcept>

namespace itmo_script {
Parser::Parser(const std::vector<Token>& tokens) : tokens(tokens), pos(0) {}

std::vector<std::unique_ptr<Stmt>> Parser::parseProgram(){
    std::vector<std::unique_ptr<Stmt>> stmts;
    while (!isAtEnd())
        stmts.push_back(parseStatement());
    return stmts;
}

std::unique_ptr<Stmt> Parser::parseStatement(){
    if (match(TokenType::FUNCTION))  return parseFunctionDecl();
    if (match(TokenType::IF))        return parseIf();
    if (match(TokenType::WHILE))     return parseWhile();
    if (match(TokenType::FOR))       return parseFor();
    if (match(TokenType::RETURN))    return parseReturn();
    if (match(TokenType::BREAK))     return std::make_unique<BreakStmt>();
    if (match(TokenType::CONTINUE))  return std::make_unique<ContinueStmt>();

    auto lhs = parseExpression();
    if (match(TokenType::ASSIGN)        ||
        match(TokenType::PLUS_ASSIGN)   ||
        match(TokenType::MINUS_ASSIGN)  ||
        match(TokenType::STAR_ASSIGN)   ||
        match(TokenType::SLASH_ASSIGN)  ||
        match(TokenType::PERCENT_ASSIGN)||  
        match(TokenType::CARET_ASSIGN))
    {
        Token opTok = previous();
        AssignStmt::Op op{};
        switch (opTok.type) {
            case TokenType::ASSIGN:         op = AssignStmt::ASSIGN;     break;
            case TokenType::PLUS_ASSIGN:    op = AssignStmt::ADD_ASSIGN; break;
            case TokenType::MINUS_ASSIGN:   op = AssignStmt::SUB_ASSIGN; break;
            case TokenType::STAR_ASSIGN:    op = AssignStmt::MUL_ASSIGN; break;
            case TokenType::SLASH_ASSIGN:   op = AssignStmt::DIV_ASSIGN; break;
            case TokenType::PERCENT_ASSIGN: op = AssignStmt::MOD_ASSIGN; break;
            case TokenType::CARET_ASSIGN:   op = AssignStmt::POW_ASSIGN; break;
            default: break;
        }

        auto rhs = parseExpression();
        return std::make_unique<AssignStmt>(op,std::move(lhs),std::move(rhs));
    }
    return std::make_unique<ExprStmt>(std::move(lhs));
}

std::unique_ptr<Stmt> Parser::parseIf(){
    auto cond = parseExpression();
    consume(TokenType::THEN, "'then' expected");

    std::vector<std::unique_ptr<Stmt>> thenPart;
    while (!check(TokenType::ELSEIF) && !check(TokenType::ELSE) && !check(TokenType::END) && !isAtEnd())
        thenPart.push_back(parseStatement());

    std::vector<IfStmt::Branch> elseifBranches;
    std::vector<std::unique_ptr<Stmt>> elsePart;

    while (true) {
        if (match(TokenType::ELSEIF)) {     
            auto c = parseExpression();
            consume(TokenType::THEN, "'then' expected");
            std::vector<std::unique_ptr<Stmt>> branch;
            while (!check(TokenType::ELSEIF) && !check(TokenType::ELSE) && !check(TokenType::END) && !isAtEnd())
                branch.push_back(parseStatement());
            IfStmt::Branch br{ std::move(c), std::move(branch) };
            elseifBranches.push_back(std::move(br));
            continue;
        }
        if (match(TokenType::ELSE)) {          
            if (match(TokenType::IF)) {  
                auto c = parseExpression();
                consume(TokenType::THEN, "'then' expected");
                std::vector<std::unique_ptr<Stmt>> branch;
                while (!check(TokenType::ELSEIF) && !check(TokenType::ELSE)
                       && !check(TokenType::END) && !isAtEnd())
                    branch.push_back(parseStatement());
                IfStmt::Branch br{ std::move(c), std::move(branch) };
                elseifBranches.push_back(std::move(br));
                continue;
            }
            while (!check(TokenType::END) && !isAtEnd())
                elsePart.push_back(parseStatement());
        }
        break;
    }

    if (!match(TokenType::END))
        throw std::runtime_error("expected 'end' after if");
    match(TokenType::IF);     

    auto node = std::make_unique<IfStmt>(std::move(cond),
                                         std::move(thenPart),
                                         std::move(elseifBranches),
                                         std::move(elsePart));
    return node;
}


std::unique_ptr<Stmt> Parser::parseWhile(){
    auto cond = parseExpression();
    std::vector<std::unique_ptr<Stmt>> body;
    while (!check(TokenType::END) && !isAtEnd())
        body.push_back(parseStatement());

    if (!match(TokenType::END))
        throw std::runtime_error("expected 'end' after while");
    match(TokenType::WHILE);
    return std::make_unique<WhileStmt>(std::move(cond), std::move(body));
}

std::unique_ptr<Stmt> Parser::parseFor(){
    if (!match(TokenType::IDENT))
        throw std::runtime_error("expected loop variable");

    std::string var = previous().text;

    if (!match(TokenType::IN))
        throw std::runtime_error("expected 'in'");

    auto iterable = parseExpression();
    std::vector<std::unique_ptr<Stmt>> body;
    while (!check(TokenType::END) && !isAtEnd())
        body.push_back(parseStatement());

    if (!match(TokenType::END))
        throw std::runtime_error("expected 'end' after for");
    match(TokenType::FOR);        
    return std::make_unique<ForStmt>(var,std::move(iterable),std::move(body));
}

std::unique_ptr<Stmt> Parser::parseReturn(){
    std::unique_ptr<Expr> value = nullptr;
    if (!check(TokenType::END) && !check(TokenType::END_OF_FILE))
        value = parseExpression();
    return std::make_unique<ReturnStmt>(std::move(value));
}

std::unique_ptr<Expr> Parser::parseExpression(){ 
    return parseOr(); 
}

std::unique_ptr<Expr> Parser::parseOr(){
    auto expr = parseAnd();
    while (match(TokenType::OR)) {
        auto rhs = parseAnd();
        expr = std::make_unique<BinaryExpr>(BinaryExpr::OR, std::move(expr), std::move(rhs));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parseAnd(){
    auto expr = parseEquality();
    while (match(TokenType::AND)) {
        auto rhs = parseEquality();
        expr = std::make_unique<BinaryExpr>(BinaryExpr::AND,
                                            std::move(expr), std::move(rhs));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parseEquality(){
    auto expr = parseComparison();
    while (match(TokenType::EQEQ) || match(TokenType::NEQ)) {
        Token op = previous();
        auto rhs = parseComparison();
        expr = std::make_unique<BinaryExpr>(
            op.type == TokenType::EQEQ ? BinaryExpr::EQ : BinaryExpr::NEQ,
            std::move(expr), std::move(rhs));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parseComparison(){
    auto expr = parseAdd();
    while (match(TokenType::LT) || match(TokenType::GT) || match(TokenType::LE) || match(TokenType::GE)){
        Token op = previous();
        auto rhs = parseAdd();

        BinaryExpr::Op bop{};
        switch (op.type) {
            case TokenType::LT: bop = BinaryExpr::LT; break;
            case TokenType::GT: bop = BinaryExpr::GT; break;
            case TokenType::LE: bop = BinaryExpr::LE; break;
            case TokenType::GE: bop = BinaryExpr::GE; break;
            default: break;
        }
        expr = std::make_unique<BinaryExpr>(bop,std::move(expr),std::move(rhs));
    }
    return expr;
}

std::unique_ptr<Stmt> Parser::parseFunctionDecl(){
    consume(TokenType::IDENT,"function name expected");
    std::string fname = previous().text;
    consume(TokenType::LPAREN,"'(' expected after name");

    std::vector<std::string> params;
    if (!check(TokenType::RPAREN))
        do {
            consume(TokenType::IDENT,"param name expected");
            params.push_back(previous().text);
        } while (match(TokenType::COMMA));
    consume(TokenType::RPAREN,"')' expected");

    std::vector<std::unique_ptr<Stmt>> body;
    while (!check(TokenType::END) && !isAtEnd())
        body.push_back(parseStatement());
    consume(TokenType::END,"'end' expected");
    consume(TokenType::FUNCTION, "'function' expected after 'end'");
    auto func = std::make_unique<FunctionExpr>(std::move(params));
    func->body = std::move(body);

    return std::make_unique<AssignStmt>(AssignStmt::ASSIGN,
                std::make_unique<VarExpr>(fname), std::move(func));
}

std::unique_ptr<FunctionExpr> Parser::parseFunctionLiteral(){
    consume(TokenType::LPAREN, "'(' expected after 'function'");
    std::vector<std::string> params;
    if (!check(TokenType::RPAREN)) {
        do {
            consume(TokenType::IDENT, "param name expected");
            params.push_back(previous().text);
        } while (match(TokenType::COMMA));
    }
    consume(TokenType::RPAREN, "')' expected after parameters");

    std::vector<std::unique_ptr<Stmt>> body;
    while (!check(TokenType::END) && !isAtEnd()) {
        body.push_back(parseStatement());
    }
    consume(TokenType::END, "end function expected");
    consume(TokenType::FUNCTION, "'function' expected after 'end'");
    auto fe = std::make_unique<FunctionExpr>(std::move(params));
    fe->body = std::move(body);
    return fe;
}



std::unique_ptr<Expr> Parser::parseAdd(){
    auto expr = parseMul();
    while (match(TokenType::PLUS) || match(TokenType::MINUS)) {
        Token op = previous();
        auto rhs = parseMul();
        expr = std::make_unique<BinaryExpr>(
            op.type == TokenType::PLUS ? BinaryExpr::ADD : BinaryExpr::SUB,
            std::move(expr), std::move(rhs));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parseMul(){
    auto expr = parsePower();
    while (match(TokenType::STAR) || match(TokenType::SLASH) || match(TokenType::PERCENT)) {
        Token op = previous();
        auto rhs = parsePower();
        BinaryExpr::Op bop = (op.type == TokenType::STAR)  ? BinaryExpr::MUL :
                             (op.type == TokenType::SLASH) ? BinaryExpr::DIV :
                                                              BinaryExpr::MOD;
        expr = std::make_unique<BinaryExpr>(bop,std::move(expr),std::move(rhs));
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parsePower(){
    auto left = parseUnary();
    if (match(TokenType::CARET)){
        auto right = parsePower();            
        return std::make_unique<BinaryExpr>(BinaryExpr::POW, std::move(left), std::move(right));
    }
    return left;
}


std::unique_ptr<Expr> Parser::parseUnary(){
    if (match(TokenType::MINUS)) {
        auto right = parseUnary();
        return std::make_unique<UnaryExpr>(UnaryExpr::NEG, std::move(right));
    }
    if (match(TokenType::NOT)) {
        auto right = parseUnary();
        return std::make_unique<UnaryExpr>(UnaryExpr::NOT, std::move(right));
    }
    if (match(TokenType::PLUS)) {
        return std::make_unique<UnaryExpr>(UnaryExpr::POS, parseUnary());
    }
    return parseCallOrIndex();

}


std::unique_ptr<Expr> Parser::parseCallOrIndex(){
    auto expr = parsePrimary();
    while (true) {
        if (match(TokenType::LPAREN)) {       
            auto call = std::make_unique<CallExpr>(std::move(expr));
            if (!check(TokenType::RPAREN)) {
                do { call->args.push_back(parseExpression()); }
                while (match(TokenType::COMMA));
            }
            consume(TokenType::RPAREN,"')' expected");
            expr = std::move(call);
        }
        else if (match(TokenType::LBRACKET)) {
            std::unique_ptr<Expr> start, end, step;
            bool isSlice = false;
            if (!check(TokenType::COLON)) {
                start = parseExpression();
            }
            if (match(TokenType::COLON)) {
                isSlice = true;
                if (!check(TokenType::RBRACKET) && !check(TokenType::COLON)) {
                    end = parseExpression();
                }
                if (match(TokenType::COLON)) {
                    if (!check(TokenType::RBRACKET)) {
                        step = parseExpression();
                    }
                }
            }
            consume(TokenType::RBRACKET, "']' expected");
            expr = std::make_unique<IndexExpr>(
                std::move(expr),
                std::move(start),
                std::move(end),
                std::move(step),
                isSlice
            );
        }
        else break;
    }
    return expr;
}

std::unique_ptr<Expr> Parser::parsePrimary(){
    if (match(TokenType::NUMBER))           return std::make_unique<NumberExpr>(std::stod(previous().text));
    if (match(TokenType::STRING_LITERAL))   return std::make_unique<StringExpr>(previous().text);
    if (match(TokenType::TRUE))             return std::make_unique<BoolExpr>(true);
    if (match(TokenType::FALSE))            return std::make_unique<BoolExpr>(false);
    if (match(TokenType::NIL))              return std::make_unique<NilExpr>();
    if (match(TokenType::FUNCTION))         return parseFunctionLiteral();
    if (match(TokenType::IDENT))            return std::make_unique<VarExpr>(previous().text);
    if (match(TokenType::LPAREN)) {
        auto e = parseExpression();
        consume(TokenType::RPAREN,"')' expected");
        return e;
    }
    if (match(TokenType::LBRACKET)) {             
        std::vector<std::unique_ptr<Expr>> elems;
        if (!check(TokenType::RBRACKET)) {
            elems.push_back(parseExpression());      
            while (match(TokenType::COMMA)) {
                if (check(TokenType::RBRACKET)) 
                    break;  
                elems.push_back(parseExpression());
            }
        }
        consume(TokenType::RBRACKET, "']' expected");
        return std::make_unique<ListExpr>(std::move(elems));
    }
    throw std::runtime_error("unexpected token: " + peek().text);
}

bool Parser::match(TokenType t){ 
    if (check(t)){ 
        advance(); 
        return true; 
    } return false; 
}


bool Parser::check(TokenType t) const{ 
    return (!isAtEnd() && peek().type == t);  
}

const Token& Parser::peek() const{ 
    return tokens[pos]; 
}

const Token& Parser::previous() const{ 
    return tokens[pos-1]; 
}

const Token& Parser::advance(){ 
    if (!isAtEnd()) 
        ++pos; 
    return previous(); 
}

bool Parser::isAtEnd() const{ 
    return peek().type == TokenType::END_OF_FILE; 
}

void Parser::consume(TokenType t,const char* msg){
    if (!match(t)) 
        throw std::runtime_error(msg);
}
} 
