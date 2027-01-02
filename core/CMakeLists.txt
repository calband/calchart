# calchart_core

# CalChart requires BISON/FLEX for the grammar
find_package(BISON REQUIRED)
find_package(FLEX REQUIRED)
find_package(CURL REQUIRED)
find_package(ZLIB REQUIRED)
find_package(nlohmann_json_schema_validator REQUIRED)

# cppcodec is header-only
find_path(CPPCODEC_INCLUDE_DIRS "cppcodec/base64_rfc4648.hpp")

# calchart_core
BISON_TARGET(
  calchart_core_parser
  contgram.y
  ${CMAKE_CURRENT_BINARY_DIR}/contgram.cpp
)

FLEX_TARGET(
  calchart_core_lexer
  contscan.l
  ${CMAKE_CURRENT_BINARY_DIR}/contscan.cpp
  COMPILE_FLAGS -i
)


add_library(
  calchart_core
  STATIC
  CalChartAngles.h
  CalChartAnimation.cpp
  CalChartAnimation.h
  CalChartAnimationErrors.h
  CalChartAnimationSheet.cpp
  CalChartAnimationSheet.h
  CalChartAnimationCommand.cpp
  CalChartAnimationCommand.h
  CalChartAnimationCompile.cpp
  CalChartAnimationCompile.h
  CalChartAnimationTypes.h
  CalChartConstants.h
  CalChartConfiguration.cpp
  CalChartConfiguration.h
  CalChartContinuity.cpp
  CalChartContinuity.h
  CalChartContinuityToken.cpp
  CalChartContinuityToken.h
  CalChartCoord.h
  CalChartDebugExport.cpp
  CalChartDebugExport.hpp
  CalChartDiagnosticInfo.cpp
  CalChartDiagnosticInfo.hpp
  CalChartCoroutine.h
  CalChartGitHubIssueSubmitter.cpp
  CalChartGitHubIssueSubmitter.hpp
  CircularLogBuffer.cpp
  CircularLogBuffer.hpp
  CalChartDrawCommand.cpp
  CalChartDrawCommand.h
  CalChartDrawCommandFwd.h
  CalChartDrawPrimatives.cpp
  CalChartDrawPrimatives.h
  CalChartFileFormat.cpp
  CalChartFileFormat.h
  CalChartImage.cpp
  CalChartImage.h
  CalChartMeasure.h
  CalChartMovePointsTool.cpp
  CalChartMovePointsTool.h
  CalChartPerformanceRegistry.cpp
  CalChartPerformanceRegistry.h
  CalChartPoint.cpp
  CalChartPoint.h
  CalChartPostScript.h
  CalChartPrintContinuityLayout.cpp
  CalChartPrintContinuityLayout.h
  CalChartRanges.h
  CalChartSelectTool.cpp
  CalChartSelectTool.h
  CalChartShapes.cpp
  CalChartShapes.h
  CalChartSheet.cpp
  CalChartSheet.h
  CalChartShow.cpp
  CalChartShow.h
  CalChartShowJsonIO.cpp
  CalChartShowJsonIO.h
  CalChartShowJsonValidator.cpp
  CalChartShowJsonValidator.h
  CalChartShowMode.cpp
  CalChartShowMode.h
  CalChartPrintShowToPS.cpp
  CalChartPrintShowToPS.hpp
  CalChartText.cpp
  CalChartText.h
  CalChartTypes.h
  CalChartUtils.h
  CalChartUtils.cpp
  e7_transition_solver.cpp
  e7_transition_solver.h
  e7_transition_solver_internal.h
  linmath.h
  parse.h
  prolog0.h
  prolog2.h
  setup0.h
  setup2.h
  UpdateChecker.cpp
  UpdateChecker.h
  viewer_translate.cpp
  viewer_translate.h
  ${BISON_calchart_core_parser_OUTPUTS}
  ${FLEX_calchart_core_lexer_OUTPUTS}
)

target_compile_definitions(calchart_core PUBLIC YY_NO_UNISTD_H)
SetupCompilerForTarget(calchart_core)

# Treat warnings as errors for core library (can be disabled with -DCORE_WARNINGS_AS_ERRORS=OFF)
if(CORE_WARNINGS_AS_ERRORS)
  if(NOT MSVC)
    target_compile_options(calchart_core PRIVATE -Werror)
    set(_generated_warnings_as_errors_off "-Wno-error")
  else()
    target_compile_options(calchart_core PRIVATE /WX)
    set(_generated_warnings_as_errors_off "/WX-")
  endif()
  
  # Exclude auto-generated Flex/Bison files from warnings-as-errors
  set_source_files_properties(
    ${BISON_calchart_core_parser_OUTPUTS}
    ${FLEX_calchart_core_lexer_OUTPUTS}
    PROPERTIES
    COMPILE_FLAGS "${_generated_warnings_as_errors_off}"
  )
  unset(_generated_warnings_as_errors_off)
endif()

# this is a hack to get contgram to build
target_include_directories(
  calchart_core
  PRIVATE
  ${PROJECT_SOURCE_DIR}/core
  INTERFACE
  ${PROJECT_SOURCE_DIR}/core
)

target_link_libraries(calchart_core PRIVATE
  nlohmann_json::nlohmann_json
  nlohmann_json_schema_validator::validator
  munkres
  CURL::libcurl
  ZLIB::ZLIB
)

target_include_directories(calchart_core PRIVATE ${CPPCODEC_INCLUDE_DIRS})

# When building on Windows with a static libcurl from vcpkg, define CURL_STATICLIB
# so curl headers avoid __declspec(dllimport) and we link statically.
if (WIN32)
  target_compile_definitions(calchart_core PRIVATE CURL_STATICLIB)
endif()

if(NOT MSVC)
  add_subdirectory(tests)
endif()
