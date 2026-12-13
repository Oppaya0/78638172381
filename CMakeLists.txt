cmake_minimum_required(VERSION 3.20)
project(FastMathSIMD_Zen4 CXX)

# Prefer clang-cl/clang++ on Windows when available; fall back to MSVC.
# Configure: cmake -Bbuild -DCMAKE_BUILD_TYPE=Release
# A/B:       cmake -Bbuild_msvc -DCMAKE_CXX_COMPILER=cl  (or leave default)
if(WIN32 AND NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    find_program(CLANG_CL clang-cl HINTS "$ENV{ProgramFiles}/LLVM/bin")
    find_program(CLANG_XX clang++ HINTS "$ENV{ProgramFiles}/LLVM/bin")
    if(CLANG_CL)
        set(CMAKE_CXX_COMPILER "${CLANG_CL}" CACHE FILEPATH "C++ compiler" FORCE)
        message(STATUS "Using clang-cl: ${CLANG_CL}")
    elseif(CLANG_XX)
        set(CMAKE_CXX_COMPILER "${CLANG_XX}" CACHE FILEPATH "C++ compiler" FORCE)
        message(STATUS "Using clang++: ${CLANG_XX}")
    endif()
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(FASTMATH_AB_COMPARE "Build MSVC+Clang bench targets side by side" OFF)
option(FASTMATH_ZNVER4 "Target AMD Zen 4 (-march=znver4 / /arch:AVX512)" ON)

add_executable(bench_zen4 bench/bench_zen4.cpp)
target_include_directories(bench_zen4 PRIVATE bench include)

if(MSVC AND NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(bench_zen4 PRIVATE /O2 /arch:AVX512 /fp:fast /EHsc)
else()
    target_compile_options(bench_zen4 PRIVATE -O3 -ffast-math -fno-vectorize -fno-slp-vectorize)
    if(FASTMATH_ZNVER4 AND CMAKE_SYSTEM_PROCESSOR MATCHES "AMD64|x86_64")
        target_compile_options(bench_zen4 PRIVATE -march=znver4)
    endif()
endif()

if(FASTMATH_AB_COMPARE)
    message(STATUS "FASTMATH_AB_COMPARE=ON: configure a second build dir with MSVC to A/B test.")
endif()
