#include "cli.hpp"

#include <iostream>

int main() {
    std::ios::sync_with_stdio(false);
    const int rc = aeh::run_cli(std::cin, std::cout, std::cerr);
    std::cout.flush();
    return rc;
}
