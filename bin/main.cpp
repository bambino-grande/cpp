#include <lib/number.h>
#include <iostream>

int main() {
    uint239_t value1 = FromString("33", 2);
    uint239_t value2 = FromString("2", 1); 
    std::cout << value1 / value2 << std::endl;
    return 0;
}

