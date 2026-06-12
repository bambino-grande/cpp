#pragma once
#include <istream>
#include <ostream>
#include <vector>
#include <string>
#include "value.h"
#include <sstream>

namespace itmo_script {
extern std::vector<std::string> callStack;
struct BreakException      : std::exception {};
struct ContinueException   : std::exception {};
struct ReturnException     : std::exception {
    Value value;
    explicit ReturnException(const Value& v) : value(v) {}
};

Value builtin_replace (const std::vector<Value>&);
Value builtin_sort    (const std::vector<Value>&);

bool MainInterpret(std::istream& input, std::ostream& output);

}
namespace std {
    inline istringstream& operator<<(istringstream& ss, const char* txt){
        ss.str(ss.str() + txt);
        ss.clear();          
        ss.seekg(0);
        return ss;
    }
    inline istringstream& operator<<(istringstream& ss, char ch){
        char buf[2]{ch, 0};
        return ss << buf;
    }
    inline istringstream& operator<<(istringstream& ss, const std::string& s){
        return ss << s.c_str();
    }
}

inline bool interpret(std::istream& in, std::ostream& out){
    return itmo_script::MainInterpret(in, out);
}

