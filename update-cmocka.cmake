# ==============================================================================
# Update CMocka Script - CMake Cross-Platform
# ==============================================================================
# Vendors a tagged CMocka release into external/cmocka/ and records what was
# imported in external/cmocka/VERSION.
#
# Usage: cmake [options] -P update-cmocka.cmake
#
# Options (set via -D BEFORE -P):
#   -DVERSION=<tag>   CMocka tag to import (default: cmocka-2.0.5)
#   -DLIST=ON         List the available release tags and exit
#   -DDRY_RUN=ON      Show what would be imported, change nothing
#   -DHELP=ON         Show this help message
#
# Only tags are accepted (never branches), so the imported code is reproducible.
# Imported: include/cmocka.h, cmocka_private.h, cmocka_assert.h, cmocka_pbc.h,
#           src/cmocka.c, LICENSE
# ==============================================================================

cmake_minimum_required(VERSION 3.16)

set(CMOCKA_URL "https://gitlab.com/cmocka/cmocka.git")
set(CMOCKA_DEFAULT_TAG "cmocka-2.0.5")
set(CMOCKA_HEADERS cmocka.h cmocka_private.h cmocka_assert.h cmocka_pbc.h)

if(DEFINED HELP)
    message("")
    message("USAGE:")
    message("  cmake [options] -P update-cmocka.cmake")
    message("")
    message("OPTIONS:")
    message("  -DVERSION=<tag>   CMocka tag to import (default: ${CMOCKA_DEFAULT_TAG})")
    message("  -DLIST=ON         List the available release tags and exit")
    message("  -DDRY_RUN=ON      Show what would be imported, change nothing")
    message("  -DHELP=ON         Show this help message")
    message("")
    message("EXAMPLES:")
    message("  cmake -DLIST=ON -P update-cmocka.cmake")
    message("  cmake -DVERSION=cmocka-2.0.5 -DDRY_RUN=ON -P update-cmocka.cmake")
    message("  cmake -DVERSION=cmocka-2.0.5 -P update-cmocka.cmake")
    message("")
    return()
endif()

find_program(GIT_EXECUTABLE git)
if(NOT GIT_EXECUTABLE)
    message(FATAL_ERROR "[ERROR] git not found in PATH")
endif()

# Release tags, oldest first
execute_process(
    COMMAND ${GIT_EXECUTABLE} ls-remote --tags --refs --sort=version:refname ${CMOCKA_URL} "cmocka-*"
    RESULT_VARIABLE LS_RESULT
    OUTPUT_VARIABLE LS_OUTPUT
    ERROR_VARIABLE LS_ERROR
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(NOT LS_RESULT EQUAL 0)
    message(FATAL_ERROR "[ERROR] Cannot reach ${CMOCKA_URL}:\n${LS_ERROR}")
endif()
string(REGEX MATCHALL "refs/tags/cmocka-[0-9][^\n]*" TAG_REFS "${LS_OUTPUT}")
set(TAGS "")
foreach(REF ${TAG_REFS})
    string(REPLACE "refs/tags/" "" TAG "${REF}")
    list(APPEND TAGS "${TAG}")
endforeach()

if(DEFINED LIST)
    message("Available CMocka tags (default: ${CMOCKA_DEFAULT_TAG}):")
    foreach(TAG ${TAGS})
        message("  ${TAG}")
    endforeach()
    return()
endif()

if(NOT DEFINED VERSION)
    set(VERSION "${CMOCKA_DEFAULT_TAG}")
endif()

if(NOT VERSION MATCHES "^cmocka-[0-9]+\\.[0-9]+\\.[0-9]+$")
    message(FATAL_ERROR "[ERROR] Invalid VERSION '${VERSION}': expected a release tag like cmocka-2.0.5\n(PowerShell: quote the argument, e.g. \"-DVERSION=cmocka-2.0.5\", otherwise the dots split it)")
endif()
list(FIND TAGS "${VERSION}" TAG_INDEX)
if(TAG_INDEX EQUAL -1)
    message(FATAL_ERROR "[ERROR] Tag '${VERSION}' not found. Use -DLIST=ON to see available tags.")
endif()

set(DEST_DIR "${CMAKE_CURRENT_LIST_DIR}/external/cmocka")
set(TMP_DIR "${CMAKE_CURRENT_LIST_DIR}/.cmocka_update_tmp")

message("")
message("========================================")
message("  Update CMocka")
message("========================================")
message("")

if(EXISTS "${DEST_DIR}/VERSION")
    file(STRINGS "${DEST_DIR}/VERSION" CURRENT_TAG_LINE REGEX "^tag=")
    message("Current: ${CURRENT_TAG_LINE}")
endif()
message("Target:  tag=${VERSION}")

if(DEFINED DRY_RUN)
    message("")
    message("[DRY RUN] Would clone ${CMOCKA_URL} (${VERSION}) and import into external/cmocka/:")
    foreach(HDR ${CMOCKA_HEADERS})
        message("  include/${HDR}")
    endforeach()
    message("  src/cmocka.c")
    message("  LICENSE, VERSION")
    message("")
    return()
endif()

file(REMOVE_RECURSE "${TMP_DIR}")

message("[1/4] Cloning ${VERSION} (shallow)...")
execute_process(
    COMMAND ${GIT_EXECUTABLE} -c advice.detachedHead=false clone --quiet --depth 1 --branch ${VERSION} ${CMOCKA_URL} "${TMP_DIR}"
    RESULT_VARIABLE CLONE_RESULT
    ERROR_VARIABLE CLONE_ERROR
)
if(NOT CLONE_RESULT EQUAL 0)
    file(REMOVE_RECURSE "${TMP_DIR}")
    message(FATAL_ERROR "[ERROR] Clone failed:\n${CLONE_ERROR}")
endif()

execute_process(COMMAND ${GIT_EXECUTABLE} rev-parse HEAD WORKING_DIRECTORY "${TMP_DIR}"
    OUTPUT_VARIABLE COMMIT OUTPUT_STRIP_TRAILING_WHITESPACE)
execute_process(COMMAND ${GIT_EXECUTABLE} log -1 --format=%cs WORKING_DIRECTORY "${TMP_DIR}"
    OUTPUT_VARIABLE COMMIT_DATE OUTPUT_STRIP_TRAILING_WHITESPACE)

message("[2/4] Checking that all required files exist...")
set(SOURCES "")
foreach(HDR ${CMOCKA_HEADERS})
    list(APPEND SOURCES "include/${HDR}")
endforeach()
list(APPEND SOURCES "src/cmocka.c" "LICENSE")
foreach(SRC ${SOURCES})
    if(NOT EXISTS "${TMP_DIR}/${SRC}")
        file(REMOVE_RECURSE "${TMP_DIR}")
        message(FATAL_ERROR "[ERROR] ${SRC} missing in ${VERSION}: the file layout changed, update this script. Nothing was modified.")
    endif()
endforeach()

message("[3/4] Importing into external/cmocka/...")
file(GLOB OLD_FILES "${DEST_DIR}/include/*" "${DEST_DIR}/src/*")
if(OLD_FILES)
    file(REMOVE ${OLD_FILES})
endif()
file(MAKE_DIRECTORY "${DEST_DIR}/include" "${DEST_DIR}/src")
foreach(SRC ${SOURCES})
    get_filename_component(SRC_DIR "${SRC}" DIRECTORY)
    file(COPY "${TMP_DIR}/${SRC}" DESTINATION "${DEST_DIR}/${SRC_DIR}")
    message("  - ${SRC}")
endforeach()

message("[4/4] Writing external/cmocka/VERSION and cleaning up...")
file(WRITE "${DEST_DIR}/VERSION"
    "tag=${VERSION}\n"
    "commit=${COMMIT}\n"
    "date=${COMMIT_DATE}\n"
    "source=${CMOCKA_URL}\n")
file(REMOVE_RECURSE "${TMP_DIR}")

message("")
message("CMocka ${VERSION} (${COMMIT}) imported.")
message("NEXT STEPS:")
message("  1. Test:    cmake -DRUN_TESTS=ON -P build.cmake")
message("  2. Review:  git status")
message("  3. Commit:  git add external/cmocka && git commit -m \"build: update cmocka to ${VERSION}\"")
message("")
