add_interface_package(dependencyGraph
        # Base Dependency Graph
        include/DependencyGraph.h
)

public_links(
        PROJECT cppns
        GROUP util
        PACKAGE core
)