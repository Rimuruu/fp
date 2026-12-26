cmake_minimum_required(VERSION 3.21)
project(fp VERSION 1.0.0 LANGUAGES CXX)

# Options: ON only when this is the main project
option(FP_BUILD_APP   "Build the executable" ${PROJECT_IS_TOP_LEVEL})
option(FP_ENABLE_LOG "Enable fp debug logs" OFF)


add_subdirectory(third_party/cxxopts)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)



# --- Library ---
add_library(fp_lib STATIC
    src/fp.cpp
)

if(FP_ENABLE_LOG)
    target_compile_definitions(fp_lib PUBLIC FP_ENABLE_LOG)
endif()

add_library(FilePack::fp ALIAS fp_lib)
target_include_directories(fp_lib PUBLIC 
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_compile_features(fp_lib PUBLIC cxx_std_20)


# --- Executable ---
if(FP_BUILD_APP)
    add_executable(fp_exe src/main.cpp)
    target_link_libraries(fp_exe PRIVATE FilePack::fp cxxopts::cxxopts)
    set_target_properties(fp_exe PROPERTIES OUTPUT_NAME fp)
endif()

install(TARGETS fp_lib fp_exe
    # remember these targets under the name "fpTargets"
    EXPORT fpTargets
    # executables and Windows .dll files go to bin
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    # shared libraries (.so, .dylib) go to lib
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    # static libraries (.a, .lib) go to lib
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

set(FP_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/fp)

install(EXPORT fpTargets
    # name of that file
    FILE fpTargets.cmake
    # users will write fp::fplib
    NAMESPACE fp::
    # where to put it
    DESTINATION ${FP_CMAKE_DIR})

file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/fpConfig.cmake
    # provides find_dependency()
    "include(CMakeFindDependencyMacro)\n"
    # find cxxopts before loading your targets
    "find_dependency(cxxopts CONFIG)\n"
    # its only line: load fpTargets.cmake from the same folder
    "include(\"\${CMAKE_CURRENT_LIST_DIR}/fpTargets.cmake\")\n")

write_basic_package_version_file(
    # output file, in the build folder
    ${CMAKE_CURRENT_BINARY_DIR}/fpConfigVersion.cmake
    # accept versions with the same major number (1.x)
    COMPATIBILITY SameMajorVersion)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/fpConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/fpConfigVersion.cmake
    DESTINATION ${FP_CMAKE_DIR})

# --- Tests ---
option(FP_BUILD_TESTS "Build the test suite" ${PROJECT_IS_TOP_LEVEL})
if(FP_BUILD_TESTS)
    include(FetchContent)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.7.1
    )
    FetchContent_MakeAvailable(Catch2)

    add_executable(fp_tests
        tests/test_roundtrip.cpp
        tests/test_cache.cpp
        tests/test_format.cpp
    )
    target_link_libraries(fp_tests PRIVATE FilePack::fp Catch2::Catch2WithMain)
    target_include_directories(fp_tests PRIVATE tests)

    include(Catch)
    catch_discover_tests(fp_tests)
endif()