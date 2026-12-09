#include <iostream>

#include "TestTrueMain.h"
#include "cppns/io/core/Printer.h"

std::vector<std::string> gLoadedModules;

struct SPrinter {
    SPrinter() {
        print << "TestTrueMain Library Loaded!" << EOL;
        loaded = true;
    }
    bool loaded = false;
};
SPrinter gPrinter;

std::vector<std::string> getModules() {
    return gLoadedModules;
}

void addModule(const std::string& str) {
    gLoadedModules.emplace_back(str);
}