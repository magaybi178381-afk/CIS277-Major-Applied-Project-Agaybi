#include "Cli.h"
#include <cstring>
#include <iostream>

int main(int argc, char** argv) {
    DispatchQueue queue;
    bool echo = false;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--echo") == 0) echo = true;
        else execute(queue, std::string("load ") + argv[i], std::cout);
    }
    std::string line;
    while (std::getline(std::cin, line)) {
        if (echo) std::cout << "> " << line << '\n';
        if (!execute(queue, line, std::cout)) break;
    }
}
