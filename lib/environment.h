#pragma once
#include <string>
#include <unordered_map>
#include <memory>
#include "value.h"

namespace itmo_script {

class Environment {
    Environment* parent;
public:
    std::unordered_map<std::string, Value> variables;

    explicit Environment(Environment* parentEnv);    
    Value* find(const std::string& name);
};
}