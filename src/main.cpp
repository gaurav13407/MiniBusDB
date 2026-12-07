#include <iostream>

#include "cli/database_cli.h"

int main() {
    minibus::DatabaseCli cli;
    cli.Run(std::cin, std::cout);
    return 0;
}
