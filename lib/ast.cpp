#include "ast.h"           
#include "value.h"
#include "environment.h"
#include "interpreter.h"  
#include <algorithm> 
#include <cmath>
#include <stdexcept>
#include <type_traits>      

namespace itmo_script {

extern Environment* globalEnv;

ExprStmt::ExprStmt(std::unique_ptr<Expr> e) : expr(std::move(e)) 
{}

NumberExpr::NumberExpr(double v) : value(v) 
{}

BoolExpr::BoolExpr(bool v) : value(v) 
{}

StringExpr::StringExpr(const std::string& v) : value(v) 
{}

NilExpr::NilExpr() 
{}

VarExpr::VarExpr(const std::string& n) : name(n) 
{}

AssignStmt::AssignStmt(Op op, 
                       std::unique_ptr<Expr> t, 
                       std::unique_ptr<Expr> v) 
    : op(op), target(std::move(t)), valueExpr(std::move(v)) 
{}

ReturnStmt::ReturnStmt(std::unique_ptr<Expr> e) : valueExpr(std::move(e)) 
{}

BinaryExpr::BinaryExpr(Op o,
                       std::unique_ptr<Expr> l,
                       std::unique_ptr<Expr> r)
    : op(o), left(std::move(l)), right(std::move(r)) {}

AssignExpr::AssignExpr(std::string n, std::unique_ptr<Expr> r)
    : name(std::move(n)), rhs(std::move(r))
{}

CallExpr::CallExpr(std::unique_ptr<Expr> f)
    : funcExpr(std::move(f)) {}

IndexExpr::IndexExpr(std::unique_ptr<Expr> tgt,
                     std::unique_ptr<Expr> idx,
                     std::unique_ptr<Expr> idxEnd,
                     std::unique_ptr<Expr> idxStep,
                     bool slice)
    : target(std::move(tgt)),
      index(std::move(idx)),
      indexEnd(std::move(idxEnd)),
      indexStep(std::move(idxStep)),
      isSlice(slice) {}

IfStmt::IfStmt(std::unique_ptr<Expr> cond,
               std::vector<std::unique_ptr<Stmt>> thenPart,
               std::vector<std::unique_ptr<Stmt>> elsePart)
{
    Branch br;
    br.cond  = std::move(cond);
    br.stmts = std::move(thenPart);
    ifBranches.push_back(std::move(br));
    elseBranch = std::move(elsePart);
}

IfStmt::IfStmt(std::unique_ptr<Expr> cond,
               std::vector<std::unique_ptr<Stmt>> thenPart,
               std::vector<Branch> elseifBranches,
               std::vector<std::unique_ptr<Stmt>> elsePart)
{
    Branch br;
    br.cond  = std::move(cond);
    br.stmts = std::move(thenPart);
    ifBranches.push_back(std::move(br));
    for (auto& branch : elseifBranches) {
        ifBranches.push_back(std::move(branch));
    }
    elseBranch = std::move(elsePart);
}

WhileStmt::WhileStmt(std::unique_ptr<Expr> c,
                     std::vector<std::unique_ptr<Stmt>> b)
    : cond(std::move(c)), body(std::move(b)) 
{}

ForStmt::ForStmt(const std::string& n,
                 std::unique_ptr<Expr> i,
                 std::vector<std::unique_ptr<Stmt>> b)
    : varName(n), iterable(std::move(i)), body(std::move(b)) 
{}

ListExpr::ListExpr(std::vector<std::unique_ptr<Expr>> elems)
    : elements(std::move(elems)) 
{}

Value UnaryExpr::eval(Environment* env)
{
    Value v = expr->eval(env);
    switch (op) {
        case POS: 
            return v;
        case NEG: 
            return Value(-v.asNumber());
        case NOT: 
            return Value(!v.isTruthy());
    }
    throw std::runtime_error("invalid unary op");
}

static bool equalValue(const Value& a, const Value& b) {
    if (a.data.index() != b.data.index())
        return false;
    if (std::holds_alternative<NullType>(a.data))
        return true;
    if (auto pa = std::get_if<double>(&a.data))
        return *pa == std::get<double>(b.data);
    if (auto pb = std::get_if<bool>(&a.data))
        return *pb == std::get<bool>(b.data);
    if (auto ps = std::get_if<std::string>(&a.data))
        return *ps == std::get<std::string>(b.data);
    if (auto ptra = std::get_if<std::shared_ptr<std::vector<Value>>>(&a.data)) {
        auto pl = *ptra;
        if (auto ptrb = std::get_if<std::shared_ptr<std::vector<Value>>>(&b.data)) {
            auto q = *ptrb;
            if (pl->size() != q->size()) return false;
            for (size_t i = 0; i < pl->size(); ++i)
                if (!equalValue((*pl)[i], (*q)[i])) return false;
            return true;
        }
        return false;
    }
    if (auto pf = std::get_if<std::shared_ptr<FunctionObject>>(&a.data))
        return pf->get() == std::get<std::shared_ptr<FunctionObject>>(b.data).get();
    return false;
}

static bool isTruthy(const Value& v) {
    if (std::holds_alternative<NullType>(v.data))                             return false;
    if (auto pd = std::get_if<double>(&v.data))                               return *pd != 0.0;
    if (auto pb = std::get_if<bool>(&v.data))                                 return *pb;
    if (auto ps = std::get_if<std::string>(&v.data))                          return !ps->empty();
    if (auto p = std::get_if<std::shared_ptr<std::vector<Value>>>(&v.data))   return !(*p)->empty();
    if (auto pf = std::get_if<std::shared_ptr<FunctionObject>>(&v.data))      return true;
    return false;
}

Value NumberExpr::eval(Environment*)      { return Value(value); }
Value BoolExpr::eval(Environment*)        { return Value(value); }
Value StringExpr::eval(Environment*)      { return Value(value); }
Value NilExpr::eval(Environment*)         { return Value(NullType{}); }

Value VarExpr::eval(Environment* env) {
    if (auto vp = env->find(name)) return *vp;
    throw std::runtime_error("Undefined variable: " + name);
}
Value ListExpr::eval(Environment* env) {
    std::vector<Value> out;
    for (auto& e : elements) out.push_back(e->eval(env));
    return Value(out);
}

Value BinaryExpr::eval(Environment* env) {
    if (op == AND) {
        Value l = left->eval(env);
        if (!isTruthy(l)) return l;          
        return right->eval(env);             
    }
    if (op == OR) {
        Value l = left->eval(env);
        if (isTruthy(l))  return l;
        return right->eval(env);
    }
    auto lv = left->eval(env);
    auto rv = right->eval(env);
    auto getNum = [&](const Value& v)->double {
        if (auto pd = std::get_if<double>(&v.data)) return *pd;
        if (auto pb = std::get_if<bool>(&v.data))   return *pb ? 1.0 : 0.0;
        throw std::runtime_error("Type error: expected number");
    };

    switch (op) {
    case ADD:
        if ((std::holds_alternative<double>(lv.data)||std::holds_alternative<bool>(lv.data)) &&
            (std::holds_alternative<double>(rv.data)||std::holds_alternative<bool>(rv.data)))
            return Value(getNum(lv)+getNum(rv));
        if (auto ls=std::get_if<std::string>(&lv.data))
            if (auto rs=std::get_if<std::string>(&rv.data))
                return Value(*ls+*rs);
        if (auto pl = std::get_if<std::shared_ptr<std::vector<Value>>>(&lv.data))
            if (auto pr = std::get_if<std::shared_ptr<std::vector<Value>>>(&rv.data)) {
                auto nl = **pl;      
                nl.insert(nl.end(), (*pr)->begin(), (*pr)->end());
                return Value(nl);
            }
        throw std::runtime_error("Type error: cannot add");
    case SUB: {
        if ((std::holds_alternative<double>(lv.data) || std::holds_alternative<bool>(lv.data)) &&
            (std::holds_alternative<double>(rv.data) || std::holds_alternative<bool>(rv.data)))
            return Value(getNum(lv) - getNum(rv));
        if (auto ls = std::get_if<std::string>(&lv.data))
            if (auto rs = std::get_if<std::string>(&rv.data)) {
                const std::string& a = *ls;
                const std::string& b = *rs;
                if (a.rfind(b) == a.size() - b.size())       
                    return Value(a.substr(0, a.size() - b.size()));
                throw std::runtime_error("Right operand is not a suffix");
            }

        throw std::runtime_error("Type error: cannot subtract");
        }

        case MUL: {
            auto emitRepeat = [&](const auto& container, double k) -> std::decay_t<decltype(container)>
            {
                using Cont = std::decay_t<decltype(container)>;

                constexpr size_t REPEAT_LIMIT = 10000000;
                k = std::floor(k);
                if (k < 0)  throw std::runtime_error("Negative repeat count");
                if (k == 0) return Cont{};
                if (k > REPEAT_LIMIT)   throw std::runtime_error("Repeat count too large");

                Cont out;

                out.reserve(container.size() * static_cast<size_t>(k));
                for (size_t i = 0; i < static_cast<size_t>(k); ++i)
                    out.insert(out.end(), container.begin(), container.end());
                return out;
            };

            if (auto psl = std::get_if<std::shared_ptr<std::vector<Value>>>(&lv.data))
                if (auto pd = std::get_if<double>(&rv.data))
                    return Value(emitRepeat(**psl, *pd));

            if (auto ps = std::get_if<std::string>(&lv.data))
                if (auto pd = std::get_if<double>(&rv.data))
                    return Value(emitRepeat(*ps, *pd));

            if (auto pd = std::get_if<double>(&lv.data))
                if (auto ps = std::get_if<std::string>(&rv.data))
                    return Value(emitRepeat(*ps, *pd));

            if (auto pld = std::get_if<double>(&lv.data))
                if (auto prd = std::get_if<double>(&rv.data))
                    return Value((*pld) * (*prd));

            throw std::runtime_error("Type error in multiplication");
        }


    case DIV: {
        double a=getNum(lv), b=getNum(rv);
        if(b==0) throw std::runtime_error("Division by zero");
        return Value(a/b);
    }
    case MOD: {
        double a=getNum(lv), b=getNum(rv);
        if(b==0) throw std::runtime_error("Modulo by zero");
        return Value(std::fmod(a,b));
    }
    case POW:
        return Value(std::pow(getNum(lv), getNum(rv)));

    case EQ:
        if (std::holds_alternative<NullType>(lv.data)||std::holds_alternative<NullType>(rv.data))
            return Value(std::holds_alternative<NullType>(lv.data) && std::holds_alternative<NullType>(rv.data));
        if ((std::holds_alternative<double>(lv.data)||std::holds_alternative<bool>(lv.data)) &&
            (std::holds_alternative<double>(rv.data)||std::holds_alternative<bool>(rv.data)))
            return Value(getNum(lv)==getNum(rv));
        if (auto ls=std::get_if<std::string>(&lv.data))
            if (auto rs=std::get_if<std::string>(&rv.data))
                return Value(*ls==*rs);
        if (auto pla = std::get_if<std::shared_ptr<std::vector<Value>>>(&lv.data))
            if (auto prb = std::get_if<std::shared_ptr<std::vector<Value>>>(&rv.data))
                return Value(equalValue(lv, rv));
        if (auto lf=std::get_if<std::shared_ptr<FunctionObject>>(&lv.data))
            if (auto rf=std::get_if<std::shared_ptr<FunctionObject>>(&rv.data))
                return Value(lf->get()==rf->get());
        throw std::runtime_error("Type error: comparing incompatible types");

    case NEQ:
        return Value(!equalValue(lv, rv));

    case LT:
        if ((std::holds_alternative<double>(lv.data)||std::holds_alternative<bool>(lv.data)) &&
            (std::holds_alternative<double>(rv.data)||std::holds_alternative<bool>(rv.data)))
            return Value(getNum(lv)<getNum(rv));
        if (auto ls=std::get_if<std::string>(&lv.data))
            if (auto rs=std::get_if<std::string>(&rv.data))
                return Value(*ls<*rs);
        throw std::runtime_error("Type error: cannot compare");

    case GT:
        if ((std::holds_alternative<double>(lv.data)||std::holds_alternative<bool>(lv.data)) &&
            (std::holds_alternative<double>(rv.data)||std::holds_alternative<bool>(rv.data)))
            return Value(getNum(lv)>getNum(rv));
        if (auto ls=std::get_if<std::string>(&lv.data))
            if (auto rs=std::get_if<std::string>(&rv.data))
                return Value(*ls>*rs);
        throw std::runtime_error("Type error: cannot compare");

    case LE:
        if ((std::holds_alternative<double>(lv.data)||std::holds_alternative<bool>(lv.data)) &&
            (std::holds_alternative<double>(rv.data)||std::holds_alternative<bool>(rv.data)))
            return Value(getNum(lv)<=getNum(rv));
        if (auto ls=std::get_if<std::string>(&lv.data))
            if (auto rs=std::get_if<std::string>(&rv.data))
                return Value(*ls<=*rs);
        throw std::runtime_error("Type error: cannot compare");

    case GE:
        if ((std::holds_alternative<double>(lv.data)||std::holds_alternative<bool>(lv.data)) &&
            (std::holds_alternative<double>(rv.data)||std::holds_alternative<bool>(rv.data)))
            return Value(getNum(lv)>=getNum(rv));
        if (auto ls=std::get_if<std::string>(&lv.data))
            if (auto rs=std::get_if<std::string>(&rv.data))
                return Value(*ls>=*rs);
        throw std::runtime_error("Type error: cannot compare");

    default:
        throw std::runtime_error("Unknown binary operator");
    }
}

Value CallExpr::eval(Environment* env) {
    auto vf = funcExpr->eval(env);
    auto fp = std::get_if<std::shared_ptr<FunctionObject>>(&vf.data);
    if (!fp || !*fp) throw std::runtime_error("Call of non-function");
    auto fn = *fp;
    std::vector<Value> argsV;
    for (auto& e: args) argsV.push_back(e->eval(env));
    if (fn->isNative) {
        return fn->nativeFunc(argsV);
    } else {
        if (argsV.size() != fn->paramNames.size())
            throw std::runtime_error("Arg count mismatch");
        Environment local(fn->closureEnv);
        for (size_t i = 0; i < fn->paramNames.size(); ++i)
            local.variables[fn->paramNames[i]] = argsV[i];
        callStack.push_back(fn->name.empty() ? "<anon>" : fn->name);
        Value result(NullType{});
        try {
            for (auto& stmtUP : fn->body) stmtUP->exec(&local);
        } catch (const ReturnException& re) {
            result = re.value;
        }
        callStack.pop_back();
        return result;
    }
}

Value FunctionExpr::eval(Environment* env) {
    auto fo = std::make_shared<FunctionObject>();
    fo->isNative    = false;
    fo->paramNames  = paramNames;
    fo->closureEnv = globalEnv;
    fo->name        = "";
    fo->body = std::move(body);    
    return Value(fo);
}

Value AssignExpr::eval(Environment* env)
{
    Value v = rhs->eval(env);          
    if (Value* slot = env->find(name)) 
        *slot = v;
    else                                     
        env->variables[name] = v;
    return v;                                
}

Value IndexExpr::eval(Environment* env) {
    Value container = target->eval(env);
    auto isNil = [](const Value& v) {
        return std::holds_alternative<NullType>(v.data);
    };
    if (auto sp = std::get_if<std::string>(&container.data)) {
        const std::string& src = *sp;
        int n = int(src.size());
        if (!isSlice) {
            int idx = int(std::floor(index->eval(env).asNumber()));
            if (idx < 0) idx += n;
            if (idx < 0 || idx >= n)
                throw std::runtime_error("Index out of range");
            return Value(std::string(1, src[idx]));
        }
        bool stepProvided = indexStep && !isNil(indexStep->eval(env));
        int step = stepProvided
                   ? int(std::floor(indexStep->eval(env).asNumber()))
                   : 1;
        if (step == 0)
            throw std::runtime_error("Slice step cannot be 0");
        int start = step > 0 ?  0 : n - 1;
        int end   = step > 0 ?  n : -1;

        if (index && !isNil(index->eval(env))) {
            start = int(std::floor(index->eval(env).asNumber()));
            if (start < 0) start += n;
        }

        if (indexEnd && !isNil(indexEnd->eval(env))) {
            end = int(std::floor(indexEnd->eval(env).asNumber()));
            if (end < 0) end += n;
        }

        if (step > 0) {
            start = std::clamp(start, 0, n);
            end   = std::clamp(end,   0, n);
        } else {
            start = std::clamp(start, -1, n - 1);
            end   = std::clamp(end,   -1, n - 1);
        }

        if (std::abs(step) > n) {
            step = step > 0 ? n : -n;
        }

        std::string out;

        int count = (step > 0)
                    ? ((end - start + step - 1) / step)
                    : ((start - end - step - 1) / (-step));
        out.reserve(std::max(0, count));
        if (step > 0) {
            for (int i = start; i < end; i += step)
                out.push_back(src[i]);
        } else {
            for (int i = start; i > end; i += step)
                out.push_back(src[i]);
        }
        return Value(out);
    }

    if (auto pp = std::get_if<std::shared_ptr<std::vector<Value>>>(&container.data)) {
        const auto& vec = **pp;
        int n = int(vec.size());

        if (!isSlice) {
            int idx = int(std::floor(index->eval(env).asNumber()));
            if (idx < 0) idx += n;
            if (idx < 0 || idx >= n)
                throw std::runtime_error("Index out of range");
            return vec.at(idx);
        }

        bool stepProvided = indexStep && !isNil(indexStep->eval(env));
        int step = stepProvided
                   ? int(std::floor(indexStep->eval(env).asNumber()))
                   : 1;
        if (step == 0)
            throw std::runtime_error("Slice step cannot be 0");

        int start = step > 0 ? 0 : n - 1;
        int end   = step > 0 ? n   : -1;

        if (index && !isNil(index->eval(env))) {
            start = int(std::floor(index->eval(env).asNumber()));
            if (start < 0) start += n;
        }
        if (indexEnd && !isNil(indexEnd->eval(env))) {
            end = int(std::floor(indexEnd->eval(env).asNumber()));
            if (end < 0) end += n;
        }

        if (step > 0) {
            start = std::clamp(start, 0, n);
            end   = std::clamp(end,   0, n);
        } else {
            start = std::clamp(start, -1, n - 1);
            end   = std::clamp(end,   -1, n - 1);
        }

        if (std::abs(step) > n) {
            step = step > 0 ? n : -n;
        }

        std::vector<Value> out;
        int reserveCount = (step > 0)
                           ? ((end - start + step - 1) / step)
                           : ((start - end - step - 1) / (-step));
        out.reserve(std::max(0, reserveCount));

        if (step > 0) {
            for (int i = start; i < end; i += step)
                out.push_back(vec[i]);
        } else {
            for (int i = start; i > end; i += step)
                out.push_back(vec[i]);
        }
        return Value(out);
    }

    throw std::runtime_error("Cannot index this type");
}




void ExprStmt::exec(Environment* env) {
    expr->eval(env);
}

void AssignStmt::exec(Environment* env) {
    if (auto idxRoot = dynamic_cast<IndexExpr*>(target.get())) {
        std::vector<Expr*> indices;
        Expr* cur = target.get();
        while (auto ie = dynamic_cast<IndexExpr*>(cur)) {
            if (ie->isSlice)
                throw std::runtime_error("Slice assignment not supported");
            indices.push_back(ie->index.get());
            cur = ie->target.get();
        }
        auto var = dynamic_cast<VarExpr*>(cur);
        if (!var) throw std::runtime_error("Invalid assignment target");
        Value* ptr = env->find(var->name);
        if (!ptr) throw std::runtime_error("Undefined variable: " + var->name);
        for (auto expr : indices) {
            auto pvec = std::get_if<std::shared_ptr<std::vector<Value>>>(&ptr->data);
            if (!pvec) throw std::runtime_error("Target is not a list");
            auto& vec = **pvec;
            int i = int(std::floor(expr->eval(env).asNumber()));
            if (i < 0) i += int(vec.size());
            if (i < 0 || i >= int(vec.size()))
                throw std::runtime_error("Index out of range");
            ptr = &vec[i];
        }
        Value rhs = valueExpr->eval(env);
        if (op == ASSIGN) {
            *ptr = rhs;
        } else {
            Value curVal = *ptr;
            BinaryExpr::Op bop;
            switch (op) {
                case ADD_ASSIGN: bop = BinaryExpr::ADD; break;
                case SUB_ASSIGN: bop = BinaryExpr::SUB; break;
                case MUL_ASSIGN: bop = BinaryExpr::MUL; break;
                case DIV_ASSIGN: bop = BinaryExpr::DIV; break;
                case MOD_ASSIGN: bop = BinaryExpr::MOD; break;
                case POW_ASSIGN: bop = BinaryExpr::POW; break;
                default: throw std::runtime_error("Unsupported compound op");
            }
            BinaryExpr be(
                bop,
                std::make_unique<LiteralExpr>(curVal),
                std::make_unique<LiteralExpr>(rhs)
            );
            *ptr = be.eval(env);
        }
        return;
    }

    if (auto var = dynamic_cast<VarExpr*>(target.get())) {
        Value rhs = valueExpr->eval(env);
        if (op == ASSIGN) {
            if (Value* existing = env->find(var->name)) {
                *existing = rhs;
            } else {
                env->variables[var->name] = rhs;
            }
        }
        else {
            Value* slot = env->find(var->name);
            if (!slot)
                throw std::runtime_error("Undefined variable: " + var->name);

            Value curVal = *slot;
            BinaryExpr::Op bop;
            switch (op) {
                case ADD_ASSIGN: bop = BinaryExpr::ADD; break;
                case SUB_ASSIGN: bop = BinaryExpr::SUB; break;
                case MUL_ASSIGN: bop = BinaryExpr::MUL; break;
                case DIV_ASSIGN: bop = BinaryExpr::DIV; break;
                case MOD_ASSIGN: bop = BinaryExpr::MOD; break;
                case POW_ASSIGN: bop = BinaryExpr::POW; break;
                default:
                    throw std::runtime_error("Unsupported compound op");
            }

            BinaryExpr be(
                bop,
                std::make_unique<LiteralExpr>(curVal),
                std::make_unique<LiteralExpr>(rhs)
            );

            *slot = be.eval(env);
        }
        if (Value* slot = env->find(var->name)) {
            if (auto fp = std::get_if<std::shared_ptr<FunctionObject>>(&slot->data)) {
                if (*fp && !(*fp)->isNative)
                    (*fp)->name = var->name;
            }
        }
        return;
    }

    throw std::runtime_error("Invalid assignment target");
}



void IfStmt::exec(Environment* env) {
    for (auto& br : ifBranches) {
        if (isTruthy(br.cond->eval(env))) {
            for (auto& s : br.stmts) s->exec(env);
            return;
        }
    }
    for (auto& s : elseBranch) s->exec(env);
}

void WhileStmt::exec(Environment* env) {
    while (isTruthy(cond->eval(env))) {
        try {
            for (auto& s : body) s->exec(env);
        } catch (const ContinueException&) {
            continue;
        } catch (const BreakException&) {
            break;
        }
    }
}

void ForStmt::exec(Environment* env) {
    Value iterableVal = iterable->eval(env);
    if (auto pp = std::get_if<std::shared_ptr<std::vector<Value>>>(&iterableVal.data)) {
        std::vector<Value> dataCopy = **pp;
        bool needBreak = false;
        for (auto& elem : dataCopy) {
            Environment loopEnv(env);
            loopEnv.variables[varName] = elem;
            try {
                for (auto& stmt : body) {
                    stmt->exec(&loopEnv);
                }
            }
            catch (const ContinueException&) {
                continue;
            }
            catch (const BreakException&) {
                needBreak = true;
            }
            if (needBreak) break;
        }
        return;
    }
    if (auto sp = std::get_if<std::string>(&iterableVal.data)) {
        std::vector<Value> dataCopy;
        dataCopy.reserve(sp->size());
        for (char c : *sp) {
            dataCopy.emplace_back(std::string(1, c));
        }

        bool needBreak = false;
        for (auto& elem : dataCopy) {
            Environment loopEnv(env);
            loopEnv.variables[varName] = elem;

            try {
                for (auto& stmt : body) {
                    stmt->exec(&loopEnv);
                }
            }
            catch (const ContinueException&) {
                continue;
            }
            catch (const BreakException&) {
                needBreak = true;
            }

            if (needBreak) break;
        }
        return;
    }
    throw std::runtime_error("Cannot iterate over this type");
}


void BreakStmt::exec(Environment*) {
    throw BreakException();
}

void ContinueStmt::exec(Environment*) {
    throw ContinueException();
}

void ReturnStmt::exec(Environment* env) {
    Value v = valueExpr ? valueExpr->eval(env) : Value(NullType{});
    throw ReturnException(v);
}
}
