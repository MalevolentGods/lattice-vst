#include "Test.h"
#include <iostream>

int main() {
    try {
        test();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
