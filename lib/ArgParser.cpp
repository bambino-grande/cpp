#include "ArgParser.h"
#include <charconv> // For std::from_chars
#include <cctype>   // For std::isspace

namespace ArgumentParser {

ArgParser::ArgParser(const std::string& description)
    : description_(description) {}

ArgParser& ArgParser::AddStringArgument(char short_name, const std::string& long_name, const std::string& help) {
    AddArgument(short_name, long_name, ArgType::String, help);
    return *this;
}

ArgParser& ArgParser::AddStringArgument(const std::string& long_name, const std::string& help) {
    return AddStringArgument('\0', long_name, help);
}

ArgParser& ArgParser::AddIntArgument(char short_name, const std::string& long_name, const std::string& help) {
    AddArgument(short_name, long_name, ArgType::Integer, help);
    return *this;
}

ArgParser& ArgParser::AddIntArgument(const std::string& long_name, const std::string& help) {
    return AddIntArgument('\0', long_name, help);
}

ArgParser& ArgParser::AddFlag(char short_name, const std::string& long_name, const std::string& help) {
    AddArgument(short_name, long_name, ArgType::Flag, help);
    return *this;
}

ArgParser& ArgParser::AddFlag(const std::string& long_name, const std::string& help) {
    return AddFlag('\0', long_name, help);
}

ArgParser& ArgParser::AddHelp(char short_name, const std::string& long_name, const std::string& help) {
    AddFlag(short_name, long_name, help);
    help_flag_name_ = long_name;
    return *this;
}

ArgParser& ArgParser::Default(const std::string& default_value) {
    arguments_[last_arg_name_].default_value = default_value;
    return *this;
}

ArgParser& ArgParser::Default(const char* default_value) {
    arguments_[last_arg_name_].default_value = std::string(default_value);
    return *this;
}

ArgParser& ArgParser::Default(int default_value) {
    arguments_[last_arg_name_].default_value = std::to_string(default_value);
    return *this;
}

ArgParser& ArgParser::Default(bool default_value) {
    if (default_value) {
        arguments_[last_arg_name_].default_value = "true";
    } else {
        arguments_[last_arg_name_].default_value = "false";
    }
    return *this;
}

ArgParser& ArgParser::MultiValue(size_t min_count) {
    arguments_[last_arg_name_].multi_value = true;
    arguments_[last_arg_name_].min_count = min_count;
    return *this;
}

ArgParser& ArgParser::Positional() {
    arguments_[last_arg_name_].positional = true;
    positional_args_order_.push_back(last_arg_name_);
    return *this;
}

ArgParser& ArgParser::StoreValue(std::string& value) {
    arguments_[last_arg_name_].store_string = &value;
    return *this;
}

ArgParser& ArgParser::StoreValues(std::vector<int>& values) {
    arguments_[last_arg_name_].store_int_vector = &values;
    return *this;
}

ArgParser& ArgParser::StoreValues(std::vector<std::string>& values) {
    arguments_[last_arg_name_].store_string_vector = &values;
    return *this;
}

ArgParser& ArgParser::StoreValue(bool& value) {
    arguments_[last_arg_name_].store_flag = &value;
    return *this;
}

bool ArgParser::Parse(int argc, char** argv) {
    std::vector<std::string> string_args(argv, argv + argc);
    return Parse(string_args);
}

bool ArgParser::Parse(const std::vector<std::string>& args) {
    ResetParserState();
    size_t i = 1; // Skip program name
    while (i < args.size()) {
        std::string arg = args[i];
        if (arg == "--") {
            ++i;
            while (i < args.size()) 
                positional_values_.push_back(args[i++]);
            break;
        } 
        else if (arg.size() >= 2 && arg.substr(0, 2) == "--") {
            if (!ParseLongOption(arg.substr(2), i, args)) 
                return false;
        } 
        else if (arg[0] == '-' && arg.size() > 1) {
            if (!ParseShortOption(arg.substr(1), i, args))
                return false;
        } 
        else 
            positional_values_.push_back(arg);
        i++;
    }
    ApplyDefaults();

    if (!help_flag_name_.empty() && GetFlag(help_flag_name_)) {
        Help();
        return true;
    }

    if (!AssignPositionalArgs() || !ValidateArgs())
        return false;
    return true;
}

std::string ArgParser::GetStringValue(const std::string& name, size_t index) const {
    const auto& arg = arguments_.at(name);
    if (index < arg.string_values.size())
        return arg.string_values[index];
    else if (!arg.default_value.empty())
        return arg.default_value;
    else 
        return "";
}

int ArgParser::GetIntValue(const std::string& name, size_t index) const {
    const auto& arg = arguments_.at(name);
    if (index < arg.int_values.size())
        return arg.int_values[index]; 
    else if (!arg.default_value.empty())
        return StringToInt(arg.default_value, nullptr);
    else 
        return 0;
}

bool ArgParser::GetFlag(const std::string& name) const {
    const auto& arg = arguments_.at(name);
    if (arg.is_set) 
        return true;
    else
        return false;
}

bool ArgParser::Help() const {
    std::cout << HelpDescription();
    return true;
}

std::string ArgParser::HelpDescription() const {
    std::ostringstream oss;
    oss << description_ << "\n\n";
    for (const auto& [name, arg] : arguments_) {
        if (arg.short_name != '\0') {
            oss << "-" << arg.short_name << ", ";
        } 
        else {
            oss << "    ";
        }
        oss << "--" << arg.long_name;
        if (arg.type != ArgType::Flag) {
            oss << "=<" << ArgTypeToString(arg.type) << ">";
        }
        if (arg.multi_value) {
            oss << " [repeated";
            if (arg.min_count > 0) {
                oss << ", min args = " << arg.min_count;
            }
            oss << "]";
        }
        if (!arg.default_value.empty()) {
            oss << " [default = " << arg.default_value << "]";
        }
        if (!arg.help.empty()) {
            oss << ", " << arg.help;
        }
        oss << "\n";
    }
    return oss.str();
}

void ArgParser::AddArgument(char short_name, const std::string& long_name, ArgType type, const std::string& help) {
    Argument arg;
    if (type == ArgType::Flag) {
        arg.default_value = "false";
    }
    arg.short_name = short_name;
    arg.long_name = long_name;
    arg.type = type;
    arg.help = help;
    arguments_[long_name] = arg;
    if (short_name != '\0') {
        short_to_long_[short_name] = long_name;
    }
    last_arg_name_ = long_name;
}

void ArgParser::ResetParserState() {
    positional_values_.clear();
    for (auto& [name, arg] : arguments_) {
        arg.is_set = false;
        arg.string_values.clear();
        arg.int_values.clear();
        if (arg.store_string) 
            *(arg.store_string) = "";
        if (arg.store_string_vector) 
            arg.store_string_vector->clear();
        if (arg.store_int_vector) 
            arg.store_int_vector->clear();
        if (arg.store_flag) *(arg.store_flag) = false;
    }
}

bool ArgParser::ParseLongOption(const std::string& option, size_t& index, const std::vector<std::string>& args) {
    size_t eq_pos = option.find('=');
    std::string name = option.substr(0, eq_pos);
    std::string value = (eq_pos != std::string::npos) ? option.substr(eq_pos + 1) : "";

    if (arguments_.count(name) == 0) {
        std::cout << "Unknown option: --" << name << std::endl;
        return false;
    }

    Argument& arg = arguments_[name];
    arg.is_set = true;

    if (arg.type == ArgType::Flag) {
        if (!value.empty()) {
            std::cout << "Flag --" << name << " should not have a value" << std::endl;
            return false;
        }
        if (arg.store_flag) 
            *(arg.store_flag) = true;
    } else {
        if (value.empty()) {
            if (++index >= args.size()) {
                std::cout << "Option --" << name << " requires a value" << std::endl;
                return false;
            }
            value = args[index];
        }
        if (!StoreValue(arg, value)) {
            return false;
        }
    }
    return true;
}

bool ArgParser::ParseShortOption(const std::string& option_string, size_t& index, const std::vector<std::string>& args) {
    size_t len = option_string.size();
    size_t j = 0;

    while (j < len) {
        char short_name = option_string[j];
        if (short_to_long_.count(short_name) == 0) {
            std::cout << "Unknown short option: -" << short_name << std::endl;
            return false;
        }
        std::string name = short_to_long_[short_name];
        Argument& arg = arguments_[name];
        arg.is_set = true;

        if (arg.type == ArgType::Flag) {
            if (arg.store_flag) 
                *(arg.store_flag) = true;
            ++j;
        } 
        else {
            std::string value;
            if (j + 1 < len && option_string[j + 1] == '=') {
                value = option_string.substr(j + 2);
                j = len; 
            } 
            else if (j + 1 < len) {
                value = option_string.substr(j + 1);
                j = len; 
            } 
            else {
                if (index + 1 >= args.size()) {
                    std::cout << "Option -" << short_name << " requires a value" << std::endl;
                    return false;
                }
                ++index;
                value = args[index];
                j = len;
            }
            if (!StoreValue(arg, value)) {
                return false;
            }
        }
    }
    return true;
}

bool ArgParser::StoreValue(Argument& arg, const std::string& value) {
    if (arg.type == ArgType::String) {
        arg.string_values.push_back(value);
        if (arg.store_string) 
            *(arg.store_string) = value;
        if (arg.store_string_vector) 
            arg.store_string_vector->push_back(value);
    } 
    else if (arg.type == ArgType::Integer) {
        int int_value;
        bool valid = StringToInt(value, &int_value);
        if (valid) {
            arg.int_values.push_back(int_value);
            if (arg.store_int_vector) 
                arg.store_int_vector->push_back(int_value);
        } 
        else {
            std::cout << "Invalid integer value for option --" << arg.long_name << ": " << value << std::endl;
            return false;
        }
    }
    return true;
}

bool ArgParser::AssignPositionalArgs() {
    size_t index = 0;
    for (const std::string& name : positional_args_order_) {
        Argument& arg = arguments_[name];
        arg.is_set = true;
        if (arg.multi_value) {
            while (index < positional_values_.size()) {
                if (!StoreValue(arg, positional_values_[index++])) {
                    return false;
                }
            }
            size_t count = arg.string_values.size() + arg.int_values.size();
            if (count < arg.min_count) {
                std::cout << "Not enough values for positional argument: " << name << std::endl;
                return false;
            }
        } 
        else {
            if (index >= positional_values_.size()) {
                std::cout << "Missing value for positional argument: " << name << std::endl;
                return false;
            }
            if (!StoreValue(arg, positional_values_[index++])) {
                return false;
            }
        }
    }
    if (index < positional_values_.size()) {
        std::cout << "Too many positional arguments" << std::endl;
        return false;
    }
    return true;
}

bool ArgParser::ValidateArgs() {
    for (const auto& [name, arg] : arguments_) {
        if (!arg.is_set && arg.default_value.empty()) {
            std::cout << "Missing required argument: --" << name << std::endl;
            return false;
        }
        if (arg.multi_value) {
            size_t count = arg.string_values.size() + arg.int_values.size();
            if (count < arg.min_count) {
                std::cout << "Not enough values for option --" << name << std::endl;
                return false;
            }
        }
    }
    return true;
}

void ArgParser::ApplyDefaults() {
    for (auto& [name, arg] : arguments_) {
        if (!arg.is_set && !arg.default_value.empty()) {
            if (arg.type == ArgType::String) {
                arg.string_values.push_back(arg.default_value);
                if (arg.store_string) 
                    *(arg.store_string) = arg.default_value;
                if (arg.store_string_vector) 
                    arg.store_string_vector->push_back(arg.default_value);
            } else if (arg.type == ArgType::Integer) {
                int int_value;
                bool valid = StringToInt(arg.default_value, &int_value);
                if (valid) {
                    arg.int_values.push_back(int_value);
                    if (arg.store_int_vector) 
                        arg.store_int_vector->push_back(int_value);
                } else {
                    std::cout << "Invalid default integer value for option --" << name << ": " << arg.default_value << std::endl;
                }
            } 
            else if (arg.type == ArgType::Flag) {
                if (arg.default_value == "true") {
                    arg.is_set = true;
                    if (arg.store_flag) 
                        *(arg.store_flag) = true;
                } 
                else {
                    if (arg.store_flag) 
                        *(arg.store_flag) = false;
                }
            }
        }
    }
}

std::string ArgParser::ArgTypeToString(ArgType type) {
    if(type == ArgType::String)
        return "string";
    else if(type == ArgType::Integer)
        return "int";
    else if(type == ArgType::Flag)
        return "flag";
    else 
        return "unknown";
    }

bool ArgParser::StringToInt(const std::string& str, int* out) const {
    int value = std::stoi(str);
    *out = value;
    return true;
}
}
