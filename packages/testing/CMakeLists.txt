if (${USE_BOOTSTRAPPER})
    # TestTrueMain block
    block()
        add_shared_package(TestTrueMain
                TestTrueMain.h
                TestTrueMain.cpp
        )

        link_to(PUBLIC
                PROJECT cppns
                GROUP util
                PACKAGE core
        )
        link_to(PUBLIC
                PROJECT cppns
                GROUP io
                PACKAGE core
        )
    endblock()

    # TestLib block
    block()
        add_shared_package(TestLib
                TestLib.h
                TestLib.cpp
        )

        link_to(PUBLIC
                PROJECT cppns
                PACKAGE TestTrueMain
        )
    endblock()

    # TestBootstrap block
    block()
        add_package_executable(TestBootstrap
                TestExec.cpp
        )
        add_test(NAME TestBootstrap COMMAND TestBootstrap)

        link_to(PUBLIC
                PROJECT cppns
                PACKAGE TestTrueMain
        )
    endblock()
endif ()