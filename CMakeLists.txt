cmake_minimum_required(VERSION 3.21)
project(fp VERSION 1.0.0 LANGUAGES CXX)

# Options: ON only when this is the main project
option(FP_BUILD_APP   "Build the executable" ${PROJECT_IS_TOP_LEVEL})
add_subdirectory(third_party/cxxopts)


# --- Library ---
add_library(fp_lib STATIC
    src/fp.cpp
)


add_library(FilePack::fp ALIAS fp_lib)
target_include_directories(fp_lib PUBLIC include)
target_compile_features(fp_lib PUBLIC cxx_std_20)
target_link_libraries(fp_lib PUBLIC cxxopts::cxxopts)

# --- Executable ---
if(FP_BUILD_APP)
    add_executable(fp_exe src/main.cpp)
    target_link_libraries(fp_exe PRIVATE FilePack::fp)
endif()

