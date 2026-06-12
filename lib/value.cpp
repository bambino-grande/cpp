#include "value.h"
#include "ast.h"
#include "environment.h"

#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace itmo_script {

FunctionObject::~FunctionObject() = default;   

Value::Value() : data(NullType{}) 
{}

Value::Value(const NullType&) : data(NullType{}) 
{}

Value::Value(double num) : data(num) 
{}

Value::Value(bool b) : data(b) 
{}

Value::Value(const std::string& str) : data(str) 
{}

Value::Value(std::shared_ptr<FunctionObject> func) : data(func) 
{}

Value::Value(const std::vector<Value>& list)
    : data(std::make_shared<std::vector<Value>>(list))
{}

std::string Value::toString() const{
    struct V {
        std::string operator()(const NullType&) const{
            return "nil";
        }
        std::string operator()(double num) const{
            if (num == 0) num = 0;
            if (std::fabs(num) >= 1.0 && num == std::floor(num)) {
                std::ostringstream ss;
                ss << std::fixed << std::setprecision(0) << num;
                return ss.str();
            }
            std::ostringstream ss;
            ss << num;
            return ss.str();

        }

        std::string operator()(bool b) const{
            return b ? "true" : "false";
        }
        
        std::string operator()(const std::string& s) const{
            return s;
        }
        std::string operator()(const std::shared_ptr<std::vector<Value>>& vec) const {
            std::string out = "[";
            for (size_t i = 0; i < vec->size(); ++i) {
                out += (*vec)[i].toString();
                if (i + 1 < vec->size()) out += ", ";
            }
            out += "]";
            return out;
        }
        std::string operator()(const std::shared_ptr<FunctionObject>& fn) const {
            return "<fn " + fn->name + ">";
        }
    };
    return std::visit(V{}, data);
}

bool Value::isTruthy() const {
    if (std::holds_alternative<NullType>(data)) 
        return false;
    if (auto pd = std::get_if<double>(&data)) 
        return (*pd) != 0.0;
    if (auto pb = std::get_if<bool>(&data)) 
        return *pb;
    if (auto ps = std::get_if<std::string>(&data)) 
        return !ps->empty();
    if (auto pl = std::get_if<std::shared_ptr<std::vector<Value>>>(&data)) 
        return !(*pl)->empty();
    if (std::holds_alternative<std::shared_ptr<FunctionObject>>(data)) 
        return true;
    return false; 
}

bool Value::equals(const Value& other) const {
    if (data.index() != other.data.index()) 
        return false;
    switch (data.index()) {
        case 0: 
            return true;
        case 1: 
            return std::get<double>(data) == std::get<double>(other.data);
        case 2:
            return std::get<bool>(data) == std::get<bool>(other.data);
        case 3:
            return std::get<std::string>(data) == std::get<std::string>(other.data);
        case 4: {
            const auto& a = *std::get<std::shared_ptr<std::vector<Value>>>(data);
            const auto& b = *std::get<std::shared_ptr<std::vector<Value>>>(other.data);
            if (a.size() != b.size()) return false;
            for (size_t i = 0; i < a.size(); ++i) {
                if (!a[i].equals(b[i])) return false;
            }

            return true;
        }
        case 5: 
            return std::get<std::shared_ptr<FunctionObject>>(data) == std::get<std::shared_ptr<FunctionObject>>(other.data);
    }
    return false;
}


bool Value::operator==(const Value& other) const{
    return equals(other);
}

bool Value::operator!=(const Value& other) const{
    return !equals(other);
}

double Value::asNumber() const {
    if (auto pd = std::get_if<double>(&data)){
        return *pd;
    }
    throw std::runtime_error("Value is not a number");
}

bool Value::asBool() const{
    return isTruthy();
}
}
