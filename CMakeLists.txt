cmake_minimum_required(VERSION 3.25)
project(activity_monitor VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BUILD_TESTS "Build unit tests" ON)
option(BUILD_BENCHMARKS "Build benchmarks" ON)
option(BUILD_PYTHON_BINDINGS "Build pybind11 module" ON)

find_package(Threads REQUIRED)

add_subdirectory(cpp)

if(BUILD_PYTHON_BINDINGS)
  find_package(Python3 COMPONENTS Interpreter Development REQUIRED)
  find_package(pybind11 CONFIG QUIET)
  if(pybind11_FOUND)
    add_subdirectory(cpp/bindings)
  else()
    message(STATUS "pybind11 not found; skipping Python bindings")
  endif()
endif()
