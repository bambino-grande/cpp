#include "environment.h"

namespace itmo_script {

Environment::Environment(Environment* parentEnv)
    : parent(parentEnv)
{}

Value* Environment::find(const std::string& name) {
    auto it = variables.find(name);
    if (it != variables.end())
        return &it->second;
    if (parent)
        return parent->find(name);
    return nullptr;
}
} 