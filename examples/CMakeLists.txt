
cmake_minimum_required(VERSION 3.20)

project(examples LANGUAGES CXX)

file(GLOB CXXSPL_EXAMPLES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")

foreach(source IN LISTS CXXSPL_EXAMPLES)
  get_filename_component(example "${source}" NAME_WE)

  add_executable(${example} "${source}")
  target_link_libraries(${example} PRIVATE cxxspl::cxxspl)
  target_compile_options(${example} PRIVATE -Wall -Wextra -Wpedantic)

  if (BUILD_TESTS)
    add_test(NAME example.${example} COMMAND ${example})
  endif()
endforeach()
