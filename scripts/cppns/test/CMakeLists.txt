# The purpose of this file is to test a subproject within another project (for example, if you include a project as a subdirectory).
# The projects also have the directory layouts that cppns, which is PORTABLE, can't test itself

define_project(
        cppns-test
        src
        LAYOUT USER
)

define_project(
        cppns-test-service
        service
        LAYOUT SERVICE
)
