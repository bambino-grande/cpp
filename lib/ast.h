#pragma once
#include <string>
#include <vector>
#include <memory>
#include "environment.h"
#include "value.h"

namespace itmo_script {

struct Expr { 
    virtual ~Expr() = default; 
    virtual Value eval(Environment* env) = 0; 
};

struct Stmt { 
    virtual ~Stmt() = default; 
    virtual void exec(Environment* env) = 0; 
};

struct NumberExpr : Expr {
    double value;
    NumberExpr(double v);
    Value eval(Environment* env) override;
};

struct BoolExpr : Expr {
    bool value;
    BoolExpr(bool v);
    Value eval(Environment* env) override;
};

struct StringExpr : Expr {
    std::string value;
    StringExpr(const std::string& v);
    Value eval(Environment* env) override;
};

struct NilExpr : Expr {
    NilExpr();
    Value eval(Environment* env) override;
};

struct VarExpr : Expr {
    std::string name;
    VarExpr(const std::string& n);
    Value eval(Environment* env) override;
};

struct LiteralExpr : Expr {
    Value v;
    explicit LiteralExpr(const Value& vv) : v(vv) {}
    Value eval(Environment*) override { return v; }
};

struct AssignExpr : Expr {
    std::string           name;
    std::unique_ptr<Expr> rhs;

    AssignExpr(std::string n, std::unique_ptr<Expr> r);
    Value eval(Environment* env) override;
};


struct BinaryExpr : Expr {
    enum Op { ADD, SUB, MUL, DIV, MOD, POW, EQ, NEQ, LT, GT, LE, GE, AND, OR };
    Op op;
    std::unique_ptr<Expr> left;
    std::unique_ptr<Expr> right;
    BinaryExpr(Op op, std::unique_ptr<Expr> l, std::unique_ptr<Expr> r);
    Value eval(Environment* env) override;
};

struct CallExpr : Expr {
    std::unique_ptr<Expr> funcExpr;
    std::vector<std::unique_ptr<Expr>> args;
    CallExpr(std::unique_ptr<Expr> func);
    Value eval(Environment* env) override;
};
 
struct FunctionExpr : Expr {
    std::vector<std::string> paramNames;
    std::vector<std::unique_ptr<Stmt>> body;
    explicit FunctionExpr(std::vector<std::string> params)
        : paramNames(std::move(params)) {}

    Value eval(Environment* env) override;
};
struct ListExpr : Expr {
    std::vector<std::unique_ptr<Expr>> elements;
    explicit ListExpr(std::vector<std::unique_ptr<Expr>> elems);   
    Value eval(Environment* env) override;
};

struct IndexExpr : Expr {
    std::unique_ptr<Expr> target, index, indexEnd, indexStep;
    bool isSlice;
    IndexExpr(std::unique_ptr<Expr> target, std::unique_ptr<Expr> idx,
              std::unique_ptr<Expr> endIdx, std::unique_ptr<Expr> step, bool slice);
    Value eval(Environment* env) override;
};

struct UnaryExpr : Expr {
    enum Op { POS, NEG, NOT };
    Op op;
    std::unique_ptr<Expr> expr;
    UnaryExpr(Op o, std::unique_ptr<Expr> e)
        : op(o), expr(std::move(e)) {}
    Value eval(Environment* env) override;
};

struct ExprStmt : Stmt {
    std::unique_ptr<Expr> expr;
    ExprStmt(std::unique_ptr<Expr> e);
    void exec(Environment* env) override;
};
struct AssignStmt : Stmt {
    enum Op { ASSIGN, ADD_ASSIGN, SUB_ASSIGN, MUL_ASSIGN, DIV_ASSIGN, MOD_ASSIGN, POW_ASSIGN };
    Op op;
    std::unique_ptr<Expr> target;
    std::unique_ptr<Expr> valueExpr;
    AssignStmt(Op op, std::unique_ptr<Expr> target, std::unique_ptr<Expr> val);
    void exec(Environment* env) override;
};

struct IfStmt : Stmt {
    struct Branch { std::unique_ptr<Expr> cond; std::vector<std::unique_ptr<Stmt>> stmts; };

    std::vector<Branch>              ifBranches;
    std::vector<std::unique_ptr<Stmt>> elseBranch;
    IfStmt() = default;                     
    IfStmt(std::unique_ptr<Expr> cond,
          std::vector<std::unique_ptr<Stmt>> thenPart,
          std::vector<std::unique_ptr<Stmt>> elsePart);
   IfStmt(std::unique_ptr<Expr> cond,
          std::vector<std::unique_ptr<Stmt>> thenPart,
          std::vector<Branch> elseifBranches,
          std::vector<std::unique_ptr<Stmt>> elsePart);
    void exec(Environment* env) override;
};

struct WhileStmt : Stmt {
    std::unique_ptr<Expr>              cond;
    std::vector<std::unique_ptr<Stmt>> body;

    WhileStmt(std::unique_ptr<Expr> cond,
              std::vector<std::unique_ptr<Stmt>> body);  
    void exec(Environment* env) override;
};

struct ForStmt : Stmt {
    std::string                        varName;
    std::unique_ptr<Expr>              iterable;
    std::vector<std::unique_ptr<Stmt>> body;

    ForStmt(const std::string& name,
            std::unique_ptr<Expr> iter,
            std::vector<std::unique_ptr<Stmt>> body);    
    void exec(Environment* env) override;
};

struct BreakStmt : Stmt {
    void exec(Environment* env) override;
};
struct ContinueStmt : Stmt {
    void exec(Environment* env) override;
};
struct ReturnStmt : Stmt {
    std::unique_ptr<Expr> valueExpr;
    ReturnStmt(std::unique_ptr<Expr> expr);
    void exec(Environment* env) override;
};
}
