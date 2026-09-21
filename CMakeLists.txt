cmake_minimum_required(VERSION 3.12)
project(BA_HRGs CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Performance-Flags für Release-Builds
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -DNDEBUG")

# OpenMP einbinden (wird von girgs intern genutzt)
find_package(OpenMP REQUIRED)

# Die installierte GIRGs-Library finden
find_package(girgs REQUIRED)

# Dein Testprogramm
add_executable(benchmark_hrg main.cpp)

# Verlinken mit OpenMP und girgs
target_link_libraries(benchmark_hrg PRIVATE 
    girgs::girgs
    girgs::hypergirgs
    OpenMP::OpenMP_CXX
)