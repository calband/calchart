# CMakeLists.txt

# some great sources to read to understand CMake:
# CMake Tutorial (https://cmake.org/cmake-tutorial/)
# CGold (https://cgold.readthedocs.io/en/latest/index.html)
# Effective Modern CMake (https://gist.github.com/mbinna/c61dbb39bca0e4fb7d1f73b0d66a4fd1)
# Creating Mac OS X Packages with CMake (https://blog.kitware.com/creating-mac-os-x-packages-with-cmake/)
#
# How to add files:
# We've structured CMake so that it will include the subdirectories needed.
# That means that when you want to add a new file, you'll have to modify the
# cmake file in that directory.

cmake_minimum_required(VERSION 3.26)

# Set this before project(), which can invoke vcpkg through the toolchain.
if(CMAKE_HOST_APPLE AND (NOT CMAKE_SYSTEM_NAME OR CMAKE_SYSTEM_NAME STREQUAL "Darwin"))
  if(NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET)
    if(DEFINED ENV{MACOSX_DEPLOYMENT_TARGET} AND NOT "$ENV{MACOSX_DEPLOYMENT_TARGET}" STREQUAL "")
      set(CMAKE_OSX_DEPLOYMENT_TARGET "$ENV{MACOSX_DEPLOYMENT_TARGET}")
    else()
      set(CMAKE_OSX_DEPLOYMENT_TARGET "14.0")
    endif()
  endif()
  if(CMAKE_OSX_DEPLOYMENT_TARGET STREQUAL "")
    message(FATAL_ERROR "CMAKE_OSX_DEPLOYMENT_TARGET must not be empty")
  endif()
  set(CMAKE_OSX_DEPLOYMENT_TARGET "${CMAKE_OSX_DEPLOYMENT_TARGET}" CACHE STRING "Minimum macOS deployment version")
  set(ENV{MACOSX_DEPLOYMENT_TARGET} "${CMAKE_OSX_DEPLOYMENT_TARGET}")
endif()

project(CalChart)

# Find Python for build scripts
find_package(Python3 COMPONENTS Interpreter)
if(NOT Python3_FOUND)
    find_package(Python COMPONENTS Interpreter)
endif()

# prevent In-source builds:
# https://towardsdatascience.com/7-tips-for-clean-cmake-scripts-c8d276587389
if(${CMAKE_SOURCE_DIR} STREQUAL ${CMAKE_BINARY_DIR})
message(FATAL_ERROR "In-source build detected!")
endif()

include(${PROJECT_SOURCE_DIR}/cmake/compiler.cmake)
include(${PROJECT_SOURCE_DIR}/cmake/version.cmake)
include(${PROJECT_SOURCE_DIR}/cmake/dependencies.cmake)

configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/ccvers.h.in
  ${PROJECT_BINARY_DIR}/version/ccvers.h
  )
include_directories(${CMAKE_CURRENT_BINARY_DIR}/version)

# CTests section
if(NOT MSVC)
  include(CTest)
else()
  enable_testing()
endif()

# Documentation
add_subdirectory(docs)

# Core library
add_subdirectory(core)

# calchart_cmd, Mac, Linux only (depends on core)
if(NOT MSVC)
  add_subdirectory(tools/calchart_cmd)
endif()

# CalChart (GUI)
add_subdirectory(src)

# Top-level tests
if(NOT MSVC)
  add_test(NAME CalChartVersion COMMAND $<TARGET_FILE:calchart_cmd> --version)
  add_test(NAME SanityTest COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/resources/tests/sanity_tester.py -d ${CMAKE_CURRENT_SOURCE_DIR}/resources/show_archive/known_good -g ${CMAKE_CURRENT_SOURCE_DIR}/resources/tests/gold.zip -c $<TARGET_FILE:calchart_cmd>)
  add_test(NAME JSONRoundtripTest COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/resources/tests/json_roundtrip_tester.py -d ${CMAKE_CURRENT_SOURCE_DIR}/resources/show_archive/known_good -c $<TARGET_FILE:calchart_cmd> -s ${CMAKE_CURRENT_SOURCE_DIR}/resources/common/show_schema_v1.json)
endif()

# CPack section
set(CPACK_PACKAGE_NAME CalChart)
set(CPACK_PACKAGE_VENDOR "The University of California Marching Band Computer Comm")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "CalChart, the tool to chart shows for the Cal Band.")
set(CPACK_ARCHIVE_COMPONENT_INSTALL ON)
set(CPACK_RESOURCE_FILE_LICENSE "${PROJECT_SOURCE_DIR}/LICENSE")
## Ensure all packaging components are available to CPack on all platforms
## so that docs and resources are included in created packages (e.g. macOS DragNDrop DMG).
if(MSVC)
  set(CPACK_COMPONENTS_ALL applications Docs Resources)
else()
  set(CPACK_COMPONENTS_ALL applications)
endif()

# information about the DragNDrop installer was from:
# https://blog.kitware.com/creating-mac-os-x-packages-with-cmake/
include(InstallRequiredSystemLibraries)
set(CPACK_DMG_DS_STORE_SETUP_SCRIPT "${PROJECT_SOURCE_DIR}/resources/macos/CalChart_CMakeDMGSetup.scpt")
set(CPACK_DMG_BACKGROUND_IMAGE "${PROJECT_SOURCE_DIR}/resources/macos/CalChart_DMGBackground.png")

# information about windows NSIS installer
set(CPACK_NSIS_MUI_ICON "${PROJECT_SOURCE_DIR}/resources/common/calchart.ico")
set(CPACK_NSIS_MUI_UNIICON "${PROJECT_SOURCE_DIR}/resources/common/calchart.ico")

set(CPACK_PACKAGE_VERSION_MAJOR "${CalChart_VERSION_MAJOR}")
set(CPACK_PACKAGE_VERSION_MINOR "${CalChart_VERSION_MINOR}")
set(CPACK_PACKAGE_VERSION_PATCH "${CalChart_VERSION_PATCH}")
set(CPACK_PACKAGE_VERSION "${CalChart_VERSION}")

set(CPACK_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}-${CPACK_PACKAGE_VERSION}")

include(CPack)
