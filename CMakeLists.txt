cmake_minimum_required(VERSION 3.10)
project(PathTracer)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Enable optimizations for release build
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -march=native")
endif()

# Add OpenMP support for parallelization
find_package(OpenMP)
if(OPENMP_FOUND)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")
endif()

# Source files
set(SOURCES
    src/main.cpp
    src/vec3.h
    src/ray.h
    src/material.h
    src/sphere.h
    src/triangle.h
    src/scene.h
    src/camera.h
    src/pathtracer.h
    src/utils.h
)

add_executable(pathtracer ${SOURCES})

# Link OpenMP if found
if(OPENMP_FOUND)
    target_link_libraries(pathtracer ${OpenMP_CXX_LIBRARIES})
endif()