#include "allocator_cli.hpp"

#include <iostream>
#include <exception>

int main() {
    try {
        AllocatorCLI cli;
        cli.run();
    }
    catch (const std::exception& e) {
        std::cerr << "Fatal error: "
            << e.what() << '\n';

        return 1;
    }

    return 0;
}