
#include <iostream>

#include "cppns/memory/Memory.h"
#include "cppns/io/core/Printer.h"

cppns_main() {

    struct Releaser {

        ~Releaser() {
            print << "Called Releaser Destructor" << EOL;
        }

        void release() const {
            print << "Removed Releaser" << EOL;
            delete this;
        }
    };

    {
        TShared<Releaser> thing = nullptr;
        print << "Created thing" << EOL;

        {
            TShared<Releaser> thing2{};
            print << "Created thing 2" << EOL;
            thing = thing2;
            print << "Set thing" << EOL;
        }
        print << "'Destroyed' thing 2" << EOL;
        {
            TShared<Releaser> thing3 = thing;
            print << "Created thing 3" << EOL;
        }
        print << "'Destroyed' thing 3" << EOL;

    }
    // Its okay that 'Removed Releaser' happens before this, because the scope ends before this does
    print << "'Destroyed' thing" << EOL << EOL << EOL;

    {
        TUnique<Releaser> thing = nullptr;
        {
            TUnique<Releaser> thing2{};
            print << "Created unique thing" << EOL;
            thing = std::move(thing2);
            print << "Moved unique thing" << EOL;
        }
        print << "'Destroyed' unique thing 2" << EOL;
    }
    print << "'Destroyed' unique thing" << EOL;

    return 0;
}