if (${USE_BOOTSTRAPPER})
    # TestTrueMain block
    block()
        add_shared_package(TestTrueMain
                TestTrueMain.h
                TestTrueMain.cpp
        )

        link_package(PUBLIC cppns-util-core)
        link_package(PUBLIC cppns-io-core)
    endblock()

    # TestLib block
    block()
        add_shared_package(TestLib
                TestLib.h
                TestLib.cpp
        )

        link_package(PUBLIC cppns-TestTrueMain)
    endblock()

    # TestBootstrap block
    block()
        add_package_executable(TestBootstrap
                TestExec.cpp
        )
        add_test(NAME TestBootstrap COMMAND TestBootstrap)

        link_package(PUBLIC cppns-TestTrueMain)
    endblock()
endif ()