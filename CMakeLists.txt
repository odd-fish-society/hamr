# hamr - a test runner scripted in cluau. The native host (src/) holds only
# what a script cannot do: processes, files, clocks, JSON and the type
# checker. The standard library (std/) is cluau, embedded in the binary.
#
# Kiln is the recommended way to build hamr (kiln.workspace.cluau); this
# CMake build is kept for those who don't use Kiln, at the same pins. Luau and
# cluau come from HAMR_LUAU_DIR / HAMR_CLUAU_DIR when given (a workspace that
# already vendors them), else from their repositories at the pinned commits
# below.
cmake_minimum_required(VERSION 3.24)
# The version is src/version.h's: `hamr --version` reports it, and a release
# tag (vX.Y.Z) must match it.
file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/src/version.h HAMR_VERSION_LINE REGEX "kVersion = \"")
string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" HAMR_VERSION "${HAMR_VERSION_LINE}")
project(hamr VERSION ${HAMR_VERSION} LANGUAGES CXX)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS src/version.h)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(HAMR_LUAU_DIR "" CACHE PATH "A Luau checkout to build against (default: fetch the pinned commit)")
set(HAMR_CLUAU_DIR "" CACHE PATH "A cluau checkout to build against (default: fetch the pinned commit)")
set(HAMR_LUAU_COMMIT 0afee00064945abbeb6e6ef2b87633564c54e176)  # Luau 0.688
set(HAMR_CLUAU_COMMIT 3d0167612e8ef566191820b3407e94056893dc8f) # cluau 0.35.0 (v0.35.0)

include(FetchContent)
if(NOT HAMR_LUAU_DIR)
    FetchContent_Declare(luau GIT_REPOSITORY https://github.com/luau-lang/luau.git
        GIT_TAG ${HAMR_LUAU_COMMIT} GIT_SHALLOW FALSE SOURCE_SUBDIR _none)
    FetchContent_MakeAvailable(luau)
    set(HAMR_LUAU_DIR ${luau_SOURCE_DIR})
endif()
if(NOT HAMR_CLUAU_DIR)
    FetchContent_Declare(cluau GIT_REPOSITORY https://github.com/odd-fish-society/cluau.git
        GIT_TAG ${HAMR_CLUAU_COMMIT} GIT_SHALLOW FALSE SOURCE_SUBDIR _none)
    FetchContent_MakeAvailable(cluau)
    set(HAMR_CLUAU_DIR ${cluau_SOURCE_DIR})
endif()

set(LUAU_BUILD_CLI OFF CACHE BOOL "" FORCE)
set(LUAU_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(LUAU_BUILD_WEB OFF CACHE BOOL "" FORCE)
add_subdirectory(${HAMR_LUAU_DIR} ${CMAKE_BINARY_DIR}/luau EXCLUDE_FROM_ALL)

file(GLOB HAMR_CLUAU_SOURCES CONFIGURE_DEPENDS ${HAMR_CLUAU_DIR}/src/translate/*.cpp)
add_library(hamr_cluau STATIC ${HAMR_CLUAU_SOURCES} ${HAMR_CLUAU_DIR}/src/check/Check.cpp)
target_include_directories(hamr_cluau PUBLIC ${HAMR_CLUAU_DIR}/include PRIVATE ${HAMR_CLUAU_DIR}/src/translate)
target_link_libraries(hamr_cluau PUBLIC Luau.Analysis)

# The standard library and the host's type declarations, embedded as the
# table Kiln's embed rule writes (hamr_std.embed.h).
file(GLOB HAMR_STD CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/std/*.cluau)
set(HAMR_EMBEDDED ${HAMR_STD} ${CMAKE_CURRENT_SOURCE_DIR}/types/host.d.luau)
set(HAMR_EMBED_DIR ${CMAKE_BINARY_DIR}/embed)
set(HAMR_EMBED_CPP ${HAMR_EMBED_DIR}/hamr_std.embed.cpp)
set(HAMR_EMBED_H ${HAMR_EMBED_DIR}/hamr_std.embed.h)
string(REPLACE ";" "|" HAMR_EMBEDDED_ARG "${HAMR_EMBEDDED}")
file(MAKE_DIRECTORY ${HAMR_EMBED_DIR})
add_custom_command(OUTPUT ${HAMR_EMBED_CPP} ${HAMR_EMBED_H}
    COMMAND ${CMAKE_COMMAND} -DNAME=hamr_std -DOUT_DIR=${HAMR_EMBED_DIR} "-DFILES=${HAMR_EMBEDDED_ARG}"
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed.cmake
    VERBATIM
    DEPENDS ${HAMR_EMBEDDED} ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed.cmake
    COMMENT "Embedding hamr's standard library")

file(GLOB HAMR_SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(hamr ${HAMR_SOURCES} ${HAMR_EMBED_CPP} ${HAMR_EMBED_H})
target_include_directories(hamr PRIVATE src ${HAMR_EMBED_DIR})
target_link_libraries(hamr PRIVATE hamr_cluau Luau.VM Luau.Compiler Luau.Analysis)
target_compile_options(hamr PRIVATE -Wall -Wextra)

# hamr's C++ test library: header-only.
add_library(hamr_test INTERFACE)
target_include_directories(hamr_test INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(hamr_test INTERFACE cxx_std_17)
add_library(hamr::test ALIAS hamr_test)

option(HAMR_BUILD_TESTS "Build the sample C++ suite hamr's own suite runs" ${PROJECT_IS_TOP_LEVEL})
if(HAMR_BUILD_TESTS)
    add_executable(hamr_sample_cases tests/cpp/sample_cases.cpp)
    target_link_libraries(hamr_sample_cases PRIVATE hamr_test)
    target_compile_options(hamr_sample_cases PRIVATE -Wall -Wextra)
endif()
