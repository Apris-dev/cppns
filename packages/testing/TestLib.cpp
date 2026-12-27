#include "TestLib.h"

#include <iostream>

#include "TestTrueMain.h"
#include "cppns/io/core/Printer.h"
#include "cppns/util/core/Paths.h"

struct SPrinter {
    SPrinter() {
        static int count = 0;
        ++count;

        print << "TestLIB Library Loaded!" << count << EOL;
        print << "TestLIB: gExecutablePath = " << gExecutablePath << EOL;
        mLoaded = true;
        addModule("TestLib");
    }
    bool mLoaded = false;
};
SPrinter gPrinter;

void printHello() {
    print << "Hello World!" << EOL;
    print << "loaded = " << (gPrinter.mLoaded ? "True" : "False") << EOL;
}
