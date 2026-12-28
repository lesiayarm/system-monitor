#include "ui/ui.h"

#include <exception>
#include <iostream>

int main() {
    try {
        return RunUI();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
