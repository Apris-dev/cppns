# Run with cmake -DSOURCE=<directory> -DDESTINATION=<directory> -P StageResources.cmake
# Makes DESTINATION show the contents of SOURCE: as a link, so edits in the source tree show up without building, or as a
# copy where links aren't allowed (Windows without Developer Mode).

cmake_minimum_required(VERSION 3.21)

cmake_path(ABSOLUTE_PATH DESTINATION NORMALIZE)

# Sets OUT_IS_LINKED to whether DESTINATION is already a link to SOURCE
function(is_linked OUT_IS_LINKED)
    set(${OUT_IS_LINKED} FALSE PARENT_SCOPE)
    if (IS_SYMLINK "${DESTINATION}")
        file(READ_SYMLINK "${DESTINATION}" LINKED_TO)
        if ("${LINKED_TO}" STREQUAL "${SOURCE}")
            set(${OUT_IS_LINKED} TRUE PARENT_SCOPE)
        endif ()
    endif ()
endfunction()

# Removes what is in the way of a link, as long as nothing is lost: an old link, or an empty directory (which a program
# creates if it runs before its resources are staged)
function(clear_destination)
    if (IS_SYMLINK "${DESTINATION}")
        file(REMOVE "${DESTINATION}")
        return()
    endif ()

    file(GLOB CONTENTS LIST_DIRECTORIES TRUE "${DESTINATION}/*" "${DESTINATION}/.*")
    if (IS_DIRECTORY "${DESTINATION}" AND NOT CONTENTS)
        file(REMOVE_RECURSE "${DESTINATION}")
    endif ()
endfunction()

is_linked(IS_LINKED)
if (IS_LINKED)
    return()
endif ()

clear_destination()

cmake_path(GET DESTINATION PARENT_PATH DESTINATION_PARENT)
file(MAKE_DIRECTORY "${DESTINATION_PARENT}")

# A directory that is still there was copied before, or has files of its own, so it is only added to
if (NOT EXISTS "${DESTINATION}")
    file(CREATE_LINK "${SOURCE}" "${DESTINATION}" RESULT LINK_RESULT SYMBOLIC)
    if ("${LINK_RESULT}" STREQUAL "0")
        return()
    endif ()
endif ()

file(COPY "${SOURCE}/" DESTINATION "${DESTINATION}")
