#include <iostream>
#include <thread>

#include "cppns/container/Vector.h"
#include "cppns/memory/Memory.h"
#include "cppns/util/core/Threading.h"
#include "cppns/util/core/Pair.h"

#include "TestShared.h"

#include "cppns/io/core/Printer.h"

cppns_main() {

    /*{
        CWorker worker;

        for (int i = 0; i < 10; ++i) {
            worker.add([] {
                print << "Hello World" << EOL;
            });
        }


        const CPersistentThread thread{worker};

        thread.wait();

        thread.sleep(5000);

        for (int i = 0; i < 10; ++i) {
            worker.add([] {
                print << "Hello World (2)" << EOL;
            });
        }

        thread.wait();

        return 0;
    }*/

    CWorker worker;
    const CThreadPool pool{worker, 10};

    for (int i = 0; i < 10; ++i) {
        worker.add([] {
            print << "Hello World!" << EOL;
        });
    }

    pool.wait();

    pool.sleep(1000);

    for (int i = 0; i < 10; ++i) {
        worker.add([] {
            print << "Hello World! (2)" << EOL;
        });
    }

    pool.wait();

    return 0;

    TThreadSafe<TVector<TUnique<SObject>>> vec;

    char c = 'y';
    while (c != 'n') {
        std::thread threadOne([&] {
            vec->push(TUnique<SObject>{100, "Thread One"});
            vec->top()->display();
            //vec->doFor(0, [](const TUnique<SObject>& obj) { obj->display(); });
            vec->popAt(static_cast<size_t>(0));
        });
        vec->push(TUnique<SObject>{101, "Thread Two"});
        vec->top()->display();
        //vec->doFor(0, [](TUnique<SObject>& obj) { obj->display(); });
        vec->popAt(static_cast<size_t>(0));

        print << "Continue?" << EOL;
        std::cin >> c;

        threadOne.join();
    }

    vec->clear();

    TPair pair{0, 50};

    print << "pair first: " << pair.first() << "pair second: " << pair.second() << EOL;

    return 0;
}