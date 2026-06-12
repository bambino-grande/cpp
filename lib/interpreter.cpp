#include "interpreter.h"
#include "lexer.h"
#include "parser.h"
#include "ast.h"
#include "value.h"
#include "environment.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace itmo_script {

Environment*  globalEnv   = nullptr;
std::istream* inputStream = nullptr;
std::ostream* outputStream= nullptr;
std::vector<std::string> callStack;

Value builtin_print(const std::vector<Value>&);
Value builtin_println(const std::vector<Value>&);
Value builtin_read(const std::vector<Value>&);
Value builtin_len(const std::vector<Value>&);
Value builtin_lower(const std::vector<Value>&);
Value builtin_upper(const std::vector<Value>&);
Value builtin_split(const std::vector<Value>&);
Value builtin_join(const std::vector<Value>&);
Value builtin_replace(const std::vector<Value>&);
Value builtin_range(const std::vector<Value>&);
Value builtin_push(const std::vector<Value>&);
Value builtin_pop(const std::vector<Value>&);
Value builtin_insert(const std::vector<Value>&);
Value builtin_remove(const std::vector<Value>&);
Value builtin_sort(const std::vector<Value>&);
Value builtin_abs(const std::vector<Value>&);
Value builtin_ceil(const std::vector<Value>&);
Value builtin_floor(const std::vector<Value>&);
Value builtin_round(const std::vector<Value>&);
Value builtin_sqrt(const std::vector<Value>&);
Value builtin_rnd(const std::vector<Value>&);
Value builtin_parse_num(const std::vector<Value>&);
Value builtin_to_string(const std::vector<Value>&);
Value builtin_stacktrace(const std::vector<Value>&);

bool MainInterpret(std::istream& input, std::ostream& output) {
    std::ostringstream oss;
    oss << input.rdbuf();
    std::string code = oss.str();
    callStack.clear();
    Environment env(nullptr);
    globalEnv    = &env;
    inputStream  = &input;
    outputStream = &output;

    auto addFunc = [&](const std::string& name,
                       std::function<Value(const std::vector<Value>&)> fn)
    {
        auto fobj = std::make_shared<FunctionObject>();
        fobj->isNative   = true;
        fobj->nativeFunc = std::move(fn);
        fobj->name       = name;
        env.variables[name] = Value(fobj);
    };

    addFunc("print",       builtin_print);
    addFunc("println",     builtin_println);
    addFunc("read",        builtin_read);
    addFunc("len",         builtin_len);
    addFunc("lower",       builtin_lower);
    addFunc("upper",       builtin_upper);
    addFunc("split",       builtin_split);
    addFunc("join",        builtin_join);
    addFunc("replace",     builtin_replace);
    addFunc("range",       builtin_range);
    addFunc("push",        builtin_push);
    addFunc("pop",         builtin_pop);
    addFunc("insert",      builtin_insert);
    addFunc("remove",      builtin_remove);
    addFunc("sort",        builtin_sort);
    addFunc("abs",         builtin_abs);
    addFunc("ceil",        builtin_ceil);
    addFunc("floor",       builtin_floor);
    addFunc("round",       builtin_round);
    addFunc("sqrt",        builtin_sqrt);
    addFunc("rnd",         builtin_rnd);
    addFunc("parse_num",   builtin_parse_num);
    addFunc("to_string",   builtin_to_string);
    addFunc("stacktrace",  builtin_stacktrace);

    try {
        Lexer lexer;
        auto tokens = lexer.tokenize(code);
        Parser parser(tokens);
        auto program = parser.parseProgram();
        for (auto& stmt : program) {
            stmt->exec(&env);
        }
    } catch (const std::exception&) {
        return false;
    }

    return true;
}

Value builtin_print(const std::vector<Value>& args) {
    if (args.size() != 1)
        throw std::runtime_error("print() expects exactly one argument");

    const Value& v = args[0];
    if (auto pd = std::get_if<double>(&v.data)) {
        double d = *pd;
        if (d == 0) d = 0;
        (*outputStream) << d;
    } else if (auto pb = std::get_if<bool>(&v.data)) {
        (*outputStream) << (*pb ? "true" : "false");
    } else if (auto ps = std::get_if<std::string>(&v.data)) {
        (*outputStream) << *ps;
    } else if (auto pp = std::get_if<std::shared_ptr<std::vector<Value>>>(&v.data)) {
        const auto& vec = **pp;
        (*outputStream) << "[";
        for (size_t i = 0; i < vec.size(); ++i) {
            (*outputStream) << vec[i].toString();
            if (i + 1 < vec.size())

                (*outputStream) << ",";
        }
        (*outputStream) << "]";

    } else if (std::holds_alternative<std::shared_ptr<FunctionObject>>(v.data)) {
        (*outputStream) << "function";
    } else {
        (*outputStream) << "nil";
    }
    return Value(NullType{});
}

Value builtin_println(const std::vector<Value>& args) {
    Value res = builtin_print(args);
    (*outputStream) << "\n";
    return res;
}

Value builtin_read(const std::vector<Value>&) {
    std::string s;
    std::getline(*inputStream, s);
    return Value(s);
}

Value builtin_len(const std::vector<Value>& args) {
    if (auto ps = std::get_if<std::string>(&args[0].data)) {
        return Value(static_cast<double>(ps->size()));
    }
    if (std::holds_alternative<std::shared_ptr<FunctionObject>>(args[0].data))
        throw std::runtime_error("len() type error");
    if (auto pp = std::get_if<std::shared_ptr<std::vector<Value>>>(&args[0].data)) {
        return Value(static_cast<double>((*pp)->size()));
    }
    throw std::runtime_error("len() type error");
}

Value builtin_lower(const std::vector<Value>& args) {
    if (auto ps = std::get_if<std::string>(&args[0].data)) {
        std::string s = *ps;
        std::transform(s.begin(), s.end(), s.begin(), ::tolower);
        return Value(s);
    }
    throw std::runtime_error("lower() type error");
}

Value builtin_upper(const std::vector<Value>& args) {
    if (auto ps = std::get_if<std::string>(&args[0].data)) {
        std::string s = *ps;
        std::transform(s.begin(), s.end(), s.begin(), ::toupper);
        return Value(s);
    }
    throw std::runtime_error("upper() type error");
}

Value builtin_split(const std::vector<Value>& args) {
    if (auto ps = std::get_if<std::string>(&args[0].data)) {
        std::string s = *ps;
        const std::string delim = std::get<std::string>(args[1].data);
        std::vector<Value> out;
        size_t pos = 0;
        while (true) {
            size_t p = s.find(delim, pos);
            if (p == std::string::npos) {
                out.emplace_back(s.substr(pos));
                break;
            }
            out.emplace_back(s.substr(pos, p - pos));
            pos = p + delim.size();
        }
        return Value(out);
    }
    throw std::runtime_error("split() type error");
}

Value builtin_join(const std::vector<Value>& args) {
    auto pp = std::get_if<std::shared_ptr<std::vector<Value>>>(&args[0].data);
    if (!pp) throw std::runtime_error("join() type error");
    const std::string delim = std::get<std::string>(args[1].data);
    for (auto& e : **pp) {
        if (!std::holds_alternative<std::string>(e.data))
            throw std::runtime_error("join() type error");
    }
    const auto& vec = **pp;
    std::ostringstream oss;
    for (size_t i = 0; i < vec.size(); ++i) {
        const auto& e = vec[i];

        if (auto pd = std::get_if<double>(&e.data)) {
            oss << *pd;
        } else if (auto pb = std::get_if<bool>(&e.data)) {
            oss << (*pb ? "true" : "false");
        } else if (auto ps = std::get_if<std::string>(&e.data)) {
            oss << *ps;
        } else {
            oss << "nil";
        }
        if (i + 1 < vec.size()) oss << delim;
    }
    return Value(oss.str());
}

Value builtin_replace(const std::vector<Value>& args) {
    if (args.size() != 3)
        throw std::runtime_error("replace(): need 3 strings");
    auto ps = std::get_if<std::string>(&args[0].data);
    auto oldstr = std::get_if<std::string>(&args[1].data);
    auto newstr = std::get_if<std::string>(&args[2].data);
    if (!ps || !oldstr || !newstr)
        throw std::runtime_error("replace() type error");
    if (oldstr->empty())
        throw std::runtime_error("replace() empty pattern error");

    std::string s = *ps;
    size_t pos = 0;
    while ((pos = s.find(*oldstr, pos)) != std::string::npos) {
        s.replace(pos, oldstr->size(), *newstr);
        pos += newstr->size();
    }
    return Value(s);
}


Value builtin_range(const std::vector<Value>& args) {
    double start = std::get<double>(args[0].data);
    double end   = std::get<double>(args[1].data);
    double step  = args.size() > 2
                   ? std::get<double>(args[2].data)
                   : 1.0;
    if (step == 0.0) throw std::runtime_error("range() step must be non-zero");
    std::vector<Value> out;
    if (step > 0) {
        for (double v = start; v < end; v += step) out.emplace_back(v);
    } else {
        for (double v = start; v > end; v += step) out.emplace_back(v);
    }
    return Value(out);
}

Value builtin_push(const std::vector<Value>& args) {
    if (args.size() < 2)
        throw std::runtime_error("push(): need list and value");
    auto pp = std::get_if<std::shared_ptr<std::vector<Value>>>(&args[0].data);
    if (!pp) throw std::runtime_error("push(): first arg is not list");
    (**pp).push_back(args[1]);

    return args[0];                        
}

Value builtin_pop(const std::vector<Value>& args) {
    if (args.empty())
        throw std::runtime_error("pop(): need list");
    auto pp = std::get_if<std::shared_ptr<std::vector<Value>>>(&args[0].data);
    if (!pp || (**pp).empty())
        throw std::runtime_error("pop(): list is empty or not a list");

    auto& v = **pp;
    Value last = v.back();
    v.pop_back();
    return last;                             
}

Value builtin_insert(const std::vector<Value>& args) {
    if (args.size() < 3)
        throw std::runtime_error("insert(): need list, index, value");
    auto pp = std::get_if<std::shared_ptr<std::vector<Value>>>(&args[0].data);
    if (!pp)
        throw std::runtime_error("insert(): first arg is not list");

    auto& v = **pp;
    int   idx = static_cast<int>(std::floor(std::get<double>(args[1].data)));
    if (idx < 0) idx += static_cast<int>(v.size());
    if (idx < 0 || idx > static_cast<int>(v.size()))
        throw std::runtime_error("insert(): index out of range");

    v.insert(v.begin() + idx, args[2]);
    return args[0];
}

Value builtin_remove(const std::vector<Value>& args) {
    if (args.size() < 2)
        throw std::runtime_error("remove(): need list and index");
    auto pp = std::get_if<std::shared_ptr<std::vector<Value>>>(&args[0].data);
    if (!pp)
        throw std::runtime_error("remove(): first arg is not list");
    auto& v = **pp;
    int   idx = static_cast<int>(std::floor(std::get<double>(args[1].data)));
    if (idx < 0) idx += static_cast<int>(v.size());
    if (idx < 0 || idx >= static_cast<int>(v.size()))
        throw std::runtime_error("remove(): index out of range");

    v.erase(v.begin() + idx);
    return args[0];
}

Value builtin_sort(const std::vector<Value>& args) {
    if (args.size() != 1)
        throw std::runtime_error("sort(): need list");
    auto pp = std::get_if<std::shared_ptr<std::vector<Value>>>(&args[0].data);
    if (!pp)
        throw std::runtime_error("sort() type error");

    auto& vec = **pp;
    auto typeCat = [](const Value& x) -> int {
        if (std::holds_alternative<double>(x.data) ||
            std::holds_alternative<bool>(x.data))
            return 0;
        if (std::holds_alternative<std::string>(x.data))
            return 1;
        return 2;
    };

    std::stable_sort(vec.begin(), vec.end(),
        [&](const Value& a, const Value& b) {
            int ca = typeCat(a), cb = typeCat(b);
            if (ca != cb) 
                return ca < cb;                   
            if (ca == 0) {                         
                auto num = [](const Value& v) {
                    if (auto pd = std::get_if<double>(&v.data)) return *pd;
                    return std::get<bool>(v.data) ? 1.0 : 0.0;
                };
                return num(a) < num(b);
            }
            if (ca == 1) {                    
                return std::get<std::string>(a.data)
                     < std::get<std::string>(b.data);
            }
            return false;                         
        });
    return args[0];
}

Value builtin_abs(const std::vector<Value>& args) {
    return Value(std::fabs(std::get<double>(args[0].data)));
}

Value builtin_ceil(const std::vector<Value>& args) {
    return Value(std::ceil(std::get<double>(args[0].data)));
}

Value builtin_floor(const std::vector<Value>& args) {
    return Value(std::floor(std::get<double>(args[0].data)));
}

Value builtin_round(const std::vector<Value>& args) {
    return Value(std::round(std::get<double>(args[0].data)));
}

Value builtin_sqrt(const std::vector<Value>& args) {
    double x = std::get<double>(args[0].data);
    if (x < 0.0) 
        throw std::runtime_error("sqrt of negative");
    return Value(std::sqrt(x));

}

Value builtin_rnd(const std::vector<Value>& args) {
    int n = static_cast<int>(std::get<double>(args[0].data));
    if (n <= 0) throw std::runtime_error("rnd() argument must be > 0");
    static std::mt19937 gen{ std::random_device{}() };
    std::uniform_int_distribution<> dist(0, n - 1);
    return Value(static_cast<double>(dist(gen)));
}
Value builtin_parse_num(const std::vector<Value>& args) {
    if (auto ps = std::get_if<std::string>(&args[0].data)) {
        std::string s = *ps;
        size_t start = 0;
        while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
            ++start;
        }
        size_t end = s.size();
        while (end > start && std::isspace(static_cast<unsigned char>(s[end-1]))) {
            --end;
        }
        if (start >= end) {
            return Value(NullType{});
        }
        s = s.substr(start, end - start);
        size_t pos = 0;
        double d;
        try {
            d = std::stod(s, &pos);
        } catch (...) {
            return Value(NullType{});
        }
        if (pos != s.size()) {
            return Value(NullType{});
        }
        return Value(d);
    }

    throw std::runtime_error("parse_num() type error");
}

Value builtin_to_string(const std::vector<Value>& args) {
    std::ostringstream oss;
    oss << std::get<double>(args[0].data);
    return Value(oss.str());
}

Value builtin_stacktrace(const std::vector<Value>&) {
    std::vector<Value> out;
    for (auto& name : callStack) {
        out.emplace_back(name);
    }
    return Value(out);
}
} 
