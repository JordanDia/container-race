cmake_minimum_required(VERSION 3.20)
project (container_race CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_EXTENSIONS OFF)

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()
set(CMAKE_CXX_FLAGS_RELEASE "-O2")

add_executable(container_race src/bench.cpp)
target_compile_options(container_race PRIVATE -Wall -Wextra)

if (MINGW)
    target_link_libraries(container_race PRIVATE stdc++exp)
endif()

