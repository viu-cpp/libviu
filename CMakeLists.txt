cmake_minimum_required(VERSION 3.25)
project(libviu VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(viu INTERFACE)
add_library(viu::viu ALIAS viu)

target_include_directories(viu INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(viu INTERFACE cxx_std_23)

include(GNUInstallDirs)

install(TARGETS viu
    EXPORT viuTargets
)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

install(EXPORT viuTargets
    FILE viuTargets.cmake
    NAMESPACE viu::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/viu
)

include(CMakePackageConfigHelpers)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/viuConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/viuConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/viuConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/viu
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/viuConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/viuConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/viu
)

option(VIU_BUILD_EXAMPLES "Build examples" ON)

if(VIU_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
