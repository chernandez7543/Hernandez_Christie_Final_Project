main.cpp
#include "production.hpp"
#include <iostream>
#include <string>

int main() {
    ProductionTracker tracker;
    std::cout << "Animation Production Tracker. Type help for commands.\n";

    std::string line;
    while (std::getline(std::cin, line) && tracker.execute(line, std::cout)) {
    }
}

