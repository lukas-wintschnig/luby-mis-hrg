cmake_minimum_required(VERSION 3.12)
project(BA_HRGs CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo) # Default to profiling mode for now
endif()

# Define flags for different build types
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -DNDEBUG")
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O3 -g -march=native -DNDEBUG")
# Debug: no optimization, full debug info, asserts enabled (no -DNDEBUG)
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g3 -fno-omit-frame-pointer")

# --- macOS OpenMP Configuration for Homebrew libomp ---
if(APPLE)
    execute_process(
        COMMAND brew --prefix libomp
        OUTPUT_VARIABLE HOMEBREW_LIBOMP_PREFIX
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
    if(HOMEBREW_LIBOMP_PREFIX)
        set(OpenMP_ROOT ${HOMEBREW_LIBOMP_PREFIX})
        set(OpenMP_CXX_FLAGS "-Xpreprocessor -fopenmp -I${HOMEBREW_LIBOMP_PREFIX}/include")
        set(OpenMP_CXX_LIB_NAMES "omp")
        set(OpenMP_omp_LIBRARY "${HOMEBREW_LIBOMP_PREFIX}/lib/libomp.dylib")
    endif()
endif()

find_package(OpenMP REQUIRED)
find_package(girgs REQUIRED)

add_executable(benchmark_hrg
    main.cpp
    Algorithms/LubyAlgorithm.cpp
    Verifier/Verifier.cpp
    Algorithms/HrgGenerator.cpp
    Core/CommandLine.cpp
    Core/CsvWriter.cpp
    Analysis/DecisionStats.cpp
)

target_link_libraries(benchmark_hrg PRIVATE
    girgs::girgs
    girgs::hypergirgs
    OpenMP::OpenMP_CXX
)

target_compile_options(benchmark_hrg PRIVATE
    $<$<CONFIG:Debug>:-fsanitize=address,undefined -fno-sanitize-recover=undefined>
)
target_link_options(benchmark_hrg PRIVATE
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)
target_compile_definitions(benchmark_hrg PRIVATE
    $<$<CONFIG:Debug>:_GLIBCXX_ASSERTIONS _LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG>
)

# If AppleClang doesn't include OpenMP headers automatically:
if(APPLE AND HOMEBREW_LIBOMP_PREFIX)
    target_include_directories(benchmark_hrg PRIVATE "${HOMEBREW_LIBOMP_PREFIX}/include")
endif()