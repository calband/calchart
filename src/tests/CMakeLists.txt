# Tests
# https://gitlab.com/CLIUtils/modern-cmake/-/blob/master/examples/extended-project/tests/CMakeLists.txt
cmake_minimum_required(VERSION 3.11)

add_executable(CalChartTests
  ${CMAKE_CURRENT_SOURCE_DIR}/DCSaveRestoreTests.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/DrawingLayoutTests.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/DiagnosticInfoTests.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/HelpManagerTests.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/RuntimeResourcesTests.cpp
  ${PROJECT_SOURCE_DIR}/src/DiagnosticInfo.cpp
  ${PROJECT_SOURCE_DIR}/src/HelpManager.cpp
  ${PROJECT_SOURCE_DIR}/src/RuntimeResources.cpp
)

SetupCompilerForTarget(CalChartTests)
PrecompileWxHeaders(CalChartTests)

target_include_directories(
  CalChartTests
  PRIVATE
  "${PROJECT_SOURCE_DIR}/src"
)

target_link_libraries(
  CalChartTests
  PRIVATE
  calchart_core
  nlohmann_json::nlohmann_json
  Catch2::Catch2WithMain
  ${wxWidgets_LIBRARIES}
)

# CTests section
if(NOT MSVC)
  add_test(NAME CalChartTests COMMAND $<TARGET_FILE:CalChartTests>)
endif()
