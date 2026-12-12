add_interface_package(dependencyGraph
        # Base Dependency Graph
        include/DependencyGraph.h
)

link_to(INTERFACE
        PROJECT cppns
        GROUP util
        PACKAGE core
)