
add_executable(tests
  main.cpp
)

target_link_libraries(tests PRIVATE cxxspl::cxxspl)

target_compile_options(tests PRIVATE -Wall -Wextra -Wpedantic)

add_test(NAME runtime COMMAND tests)

# Each compile_fail/*.cpp must fail to build with the diagnostic from its "// expect: <regex>" line
file(GLOB CXXSPL_COMPILE_FAIL CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/compile_fail/*.cpp")

foreach(source IN LISTS CXXSPL_COMPILE_FAIL)
  get_filename_component(name "${source}" NAME_WE)
  set(target cxxspl_compile_fail_${name})

  file(STRINGS "${source}" expect REGEX "^// expect: " LIMIT_COUNT 1)
  string(REPLACE "// expect: " "" expect "${expect}")
  if (expect STREQUAL "")
    message(FATAL_ERROR "${source}: missing '// expect: <regex>' line")
  endif()

  add_library(${target} OBJECT EXCLUDE_FROM_ALL "${source}")
  target_link_libraries(${target} PRIVATE cxxspl::cxxspl)
  set_target_properties(${target} PROPERTIES EXCLUDE_FROM_DEFAULT_BUILD TRUE)

  add_test(
    NAME compile_fail.${name}
    COMMAND ${CMAKE_COMMAND} --build "${CMAKE_BINARY_DIR}" --target ${target} --config $<CONFIG>
  )
  set_tests_properties(compile_fail.${name} PROPERTIES
    PASS_REGULAR_EXPRESSION "${expect}"
    # All cases build in the same tree; parallel builds would fight over the build lock
    RESOURCE_LOCK cxxspl_build_tree
  )
endforeach()
