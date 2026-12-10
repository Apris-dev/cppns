#TODO: convert to something like 'create_grouped_package' or 'create_group' etc.
# (This group would be CPPNS)
# Each sub-package will always start with {group0}-{group1}-{package}
# Each project will always be a group
# Each group is linked to it's direct children, Ex:
## {group1} -> {package0} | {group1} -> {package1}
## {group0} -> {group1}

# Each package needs to be inside a group
# Every group can have a sub-group
# Every group is a target
# Every group links to it's children (either sub-groups or packages)
add_packages(
        cppns
        util
        memory
        container
        io
        dependencyGraph
)