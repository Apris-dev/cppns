if (${USE_BOOTSTRAPPER})
    # TestTrueMain block
    block()
        add_shared_package(TestTrueMain
                TestTrueMain.h
                TestTrueMain.cpp
        )

        public_links(
                PROJECT cppns
                GROUP util
                PACKAGE core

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

        public_links(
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

        public_links(
                PROJECT cppns
                PACKAGE TestTrueMain
        )
    endblock()
endif ()