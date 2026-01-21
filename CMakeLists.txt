
cmake_minimum_required(VERSION 3.20)

# set(CMAKE_CXX_STANDARD 20)
# set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(cxxstp LANGUAGES CXX)

file(GLOB_RECURSE CXXSTP_SRCS
  "include/**/*.hpp"
)

add_compile_options(
  # -Wall -Wextra -Wpedantic -nostdinc++ 
  --std=c++2b
)

add_library(cxxstp INTERFACE
  ${CXXSTP_SRCS}
)

target_include_directories(cxxstp
  INTERFACE
    include
)

add_subdirectory(tests)
