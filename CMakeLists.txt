
cmake_minimum_required(VERSION 3.21)

project(cxxspl VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)

option(BUILD_TESTS "Build the tests" ${PROJECT_IS_TOP_LEVEL})
option(BUILD_EXAMPLES "Build the examples" ${PROJECT_IS_TOP_LEVEL})
option(CXXSPL_INSTALL "Generate the install rules" ${PROJECT_IS_TOP_LEVEL})

add_library(cxxspl INTERFACE)
add_library(cxxspl::cxxspl ALIAS cxxspl)

target_include_directories(cxxspl
  INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(cxxspl INTERFACE cxx_std_23)

if (CXXSPL_INSTALL)
  include(CMakePackageConfigHelpers)

  set(CXXSPL_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/cxxspl)

  install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
  install(FILES LICENSE DESTINATION ${CMAKE_INSTALL_DOCDIR})

  install(TARGETS cxxspl EXPORT cxxspl-targets)
  install(EXPORT cxxspl-targets
    FILE cxxspl-targets.cmake
    NAMESPACE cxxspl::
    DESTINATION ${CXXSPL_CMAKE_DIR}
  )

  configure_package_config_file(
    cmake/cxxspl-config.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/cxxspl-config.cmake
    INSTALL_DESTINATION ${CXXSPL_CMAKE_DIR}
  )
  write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/cxxspl-config-version.cmake
    COMPATIBILITY SameMajorVersion
    ARCH_INDEPENDENT
  )
  install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/cxxspl-config.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/cxxspl-config-version.cmake
    DESTINATION ${CXXSPL_CMAKE_DIR}
  )
endif()

if (BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

if (BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()
