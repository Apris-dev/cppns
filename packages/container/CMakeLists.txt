add_interface_package(container
        # Base Classes
        include/Container.h
        include/SequenceContainer.h
        include/AssociativeContainer.h
        include/SelfAssociativeContainer.h

        # Sequence Containers
        include/Vector.h
        include/Deque.h
        include/List.h
        include/ForwardList.h
        include/Array.h

        # Sorted Sequence Containers
        include/MinHeap.h
        include/MaxHeap.h

        # Container Adaptors
        include/Queue.h
        include/Stack.h

        # Associative Containers
        include/Set.h
        include/MultiSet.h
        include/Map.h
        include/MultiMap.h

        # Sorted Associative Containers
        include/PrioritySet.h
        include/PriorityMultiSet.h
        include/PriorityMap.h
        include/PriorityMultiMap.h

        # Generic
        include/Span.h
)

link_to(INTERFACE
        PROJECT cppns
        GROUP util
        PACKAGE core
)

link_to(INTERFACE
        PROJECT cppns
        GROUP util
        PACKAGE traits
)

link_to(INTERFACE
        PROJECT cppns
        GROUP io
        PACKAGE core
)
