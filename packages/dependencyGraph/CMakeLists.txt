add_interface_package(dependencyGraph
        # Base Dependency Graph
        include/DependencyGraph.h
)

public_link(
        PROJECT cppns
        GROUP util
        PACKAGE core
)