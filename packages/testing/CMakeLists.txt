is_bootstrapper_enabled(IS_BOOTSTRAPPER_ENABLED)
if (IS_BOOTSTRAPPER_ENABLED)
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

    add_shared_package(TestLib
            TestLib.h
            TestLib.cpp
    )

    public_links(
            PROJECT cppns
            PACKAGE TestTrueMain
    )

    add_package_executable(TestBootstrap
            TestExec.cpp
    )
    add_test(NAME TestBootstrap COMMAND TestBootstrap)

    public_links(
            PROJECT cppns
            PACKAGE TestTrueMain
    )
endif ()