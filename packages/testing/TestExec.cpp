#include <iostream>
#include <vector>
#include <algorithm>

#include "TestTrueMain.h"

#include "cppns/io/core/Printer.h"

#ifndef USING_BOOTSTRAPPER
int main() {
    print << "Bootstrapper is not enabled!" << EOL;

    return 0;
}
#else
EXPORTC int run() {

    print << "TestExec Called" << EOL;

    print << "Loaded Modules:" << EOL;

    std::vector<std::string> modules = getModules();

    if (std::find(modules.begin(), modules.end(), "TestLib") != modules.end()) {
        print << "Found TestLib!" << EOL;
        return 0;
    }

    print << "Could not find TestLib!" << EOL;
    return 1;
}
#endif