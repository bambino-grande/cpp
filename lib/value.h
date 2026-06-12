#pragma once
#include <variant>
#include <string>
#include <vector>
#include <memory>
#include <functional>

namespace itmo_script {

struct NullType {};
struct Stmt;
class Environment;
struct FunctionObject; 

struct Value {
    using VariantType = std::variant<NullType,               
                                      double,    
                                      bool,            
                                      std::string,                    
                                      std::shared_ptr<std::vector<Value>>,  
                                      std::shared_ptr<FunctionObject>>;      
    VariantType data;

    Value();
    explicit Value(const NullType&);
    explicit Value(double num);
    explicit Value(bool b);
    explicit Value(const std::string& str);
    explicit Value(const std::vector<Value>& list);
    explicit Value(std::shared_ptr<FunctionObject> func);

    std::string toString() const;  
    bool isTruthy() const;   
    bool equals(const Value&) const;
    friend void swap(Value& a, Value& b) noexcept {
        std::swap(a.data, b.data);
    }

    bool operator==(const Value& rhs) const;
    bool operator!=(const Value& rhs) const;

    double asNumber() const;   
    bool   asBool()   const;   
};

struct FunctionObject {
    bool isNative = false;
    std::function<Value(const std::vector<Value>&)> nativeFunc;

    std::vector<std::string> paramNames;
    std::vector<std::unique_ptr<Stmt>> body;
    Environment* closureEnv = nullptr;
    std::string name;

    FunctionObject() = default;
    ~FunctionObject();                          
};
}