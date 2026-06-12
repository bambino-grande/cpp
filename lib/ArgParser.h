#include <string>
#include <unordered_map>
#include <vector>
#include <sstream>
#include <iostream>
#include <algorithm>

namespace ArgumentParser {

class ArgParser {
public:
    ArgParser(const std::string& description);
    ArgParser& AddStringArgument(char short_name, const std::string& long_name, const std::string& help = "");
    ArgParser& AddStringArgument(const std::string& long_name, const std::string& help = "");
    ArgParser& AddIntArgument(char short_name, const std::string& long_name, const std::string& help = "");
    ArgParser& AddIntArgument(const std::string& long_name, const std::string& help = "");
    ArgParser& AddFlag(char short_name, const std::string& long_name, const std::string& help = "");
    ArgParser& AddFlag(const std::string& long_name, const std::string& help = "");
    ArgParser& AddHelp(char short_name = 'h', const std::string& long_name = "help", const std::string& help = "Display this help and exit");
    ArgParser& Default(const std::string& default_value);
    ArgParser& Default(const char* default_value);
    ArgParser& Default(int default_value);
    ArgParser& Default(bool default_value);
    ArgParser& MultiValue(size_t min_count = 0);
    ArgParser& Positional();
    ArgParser& StoreValue(std::string& value);
    ArgParser& StoreValues(std::vector<int>& values);
    ArgParser& StoreValues(std::vector<std::string>& values);
    ArgParser& StoreValue(bool& value);
    bool Parse(int argc, char** argv);
    bool Parse(const std::vector<std::string>& args);
    std::string GetStringValue(const std::string& name, size_t index = 0) const;
    int GetIntValue(const std::string& name, size_t index = 0) const;
    bool GetFlag(const std::string& name) const;
    bool Help() const;
    std::string HelpDescription() const;

private:
    enum class ArgType { String, Integer, Flag };

    struct Argument {
        char short_name = '\0';
        std::string long_name;
        ArgType type;
        std::string help;
        std::string default_value;
        bool multi_value = false;
        size_t min_count = 0;
        bool positional = false;
        bool is_set = false;
        std::string* store_string = nullptr;
        std::vector<int>* store_int_vector = nullptr;
        std::vector<std::string>* store_string_vector = nullptr;
        bool* store_flag = nullptr;
        std::vector<std::string> string_values;
        std::vector<int> int_values;
    };

    bool StoreValue(Argument& arg, const std::string& value);
    bool StringToInt(const std::string& str, int* out) const;
    void AddArgument(char short_name, const std::string& long_name, ArgType type, const std::string& help);
    void ResetParserState();
    bool ParseLongOption(const std::string& option, size_t& index, const std::vector<std::string>& args);
    bool ParseShortOption(const std::string& option_string, size_t& index, const std::vector<std::string>& args);
    bool AssignPositionalArgs();
    bool ValidateArgs();
    void ApplyDefaults();
    static std::string ArgTypeToString(ArgType type);

    std::string description_;
    std::unordered_map<std::string, Argument> arguments_;
    std::unordered_map<char, std::string> short_to_long_;
    std::vector<std::string> positional_args_order_;
    std::vector<std::string> positional_values_;
    std::string last_arg_name_;
    std::string help_flag_name_;
};
}