#include <iostream>

#include "TestTrueMain.h"
#include "cppns/io/core/Printer.h"

std::vector<std::string> gLoadedModules;

struct SPrinter {
    SPrinter() {
        print << "TestTrueMain Library Loaded!" << EOL;
        mLoaded = true;
    }
    bool mLoaded = false;
};
SPrinter gPrinter;

std::vector<std::string> getModules() {
    return gLoadedModules;
}

void addModule(const std::string& inStr) {
    gLoadedModules.emplace_back(inStr);
}