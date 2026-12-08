#TODO: convert to something like 'create_grouped_package' or 'create_group' etc.
# (This group would be CPPNS)
# Each sub-package will always start with {group0}-{group1}-{package}
# Each project will always be a group
# Each group is linked to it's direct children, Ex:
## {group1} -> {package0} | {group1} -> {package1}
## {group0} -> {group1}
add_packages(
        cppns
        util
        memory
        container
        io
        dependencyGraph
)