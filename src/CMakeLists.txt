# CalChart CMake

# Include viewer HTML embedding support
include(${PROJECT_SOURCE_DIR}/cmake/EmbedViewerHtml.cmake)

# Build the viewer as a subdirectory (uses viewer/CMakeLists.txt)
if(WIN32)
  find_program(NPM_EXECUTABLE NAMES npm.cmd REQUIRED)
endif()
add_subdirectory(${PROJECT_SOURCE_DIR}/viewer ${CMAKE_CURRENT_BINARY_DIR}/viewer)

# Generate viewer HTML header from submodule
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/viewer/index.html")
set(VIEWER_HTML_HEADER "${CMAKE_CURRENT_BINARY_DIR}/generated/CalChartViewerHtml.h")
embed_viewer_html(CalChart "${PROJECT_SOURCE_DIR}/viewer" "${VIEWER_HTML_HEADER}")

# Inform developers about viewer integration mode
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  message(STATUS "CalChart Viewer: Debug mode - will serve from ${PROJECT_SOURCE_DIR}/viewer (live editing enabled)")
else()
  message(STATUS "CalChart Viewer: Release mode - using embedded HTML")
endif()

# CalChart docs (excludes developer-only docs in DeveloperDocs/)
file(
  GLOB CalChartDocs
    "${PROJECT_SOURCE_DIR}/docs/*"
)

# Split CalChartDocs into plain files and directories so we can install them
# appropriately (install FILES cannot be given directories).
set(CalChartDocFiles)
set(CalChartDocDirs)
foreach(_doc ${CalChartDocs})
  if(IS_DIRECTORY ${_doc})
    list(APPEND CalChartDocDirs ${_doc})
  else()
    list(APPEND CalChartDocFiles ${_doc})
  endif()
endforeach()

file(
  GLOB CalChartResources
    "${PROJECT_SOURCE_DIR}/resources/common/*"
)

source_group(
  "Resources" FILES
  ${CalChartDocs}
  ${CalChartResources}
)

add_executable(
  CalChart
  AnimationCanvas.cpp
  AnimationCanvas.h
  AnimationErrorsPanel.cpp
  AnimationErrorsPanel.h
  AnimationPanel.cpp
  AnimationPanel.h
  AnimationSprites.cpp
  AnimationSprites.hpp
  BackgroundImages.cpp
  BackgroundImages.h
  BeatMapDialog.cpp
  BeatMapDialog.hpp
  BugReportDialog.cpp
  BugReportDialog.h
  GitHubIssueSubmitter.cpp
  GitHubIssueSubmitter.hpp
  CCOmniviewCanvas.cpp
  CCOmniviewCanvas.h
  CalChartApp.cpp
  CalChartApp.h
  CalChartCoordHelper.h
  CalChartLogTarget.cpp
  CalChartLogTarget.h
  CalChartDoc.cpp
  CalChartDoc.h
  CalChartDocCommand.cpp
  CalChartDocCommand.h
  CalChartDrawing.h
  DiagnosticInfo.cpp
  DiagnosticInfo.h
  CalChartDrawing.cpp
  CalChartDrawingGetMinSize.h
  CalChartDrawingLayout.h
  CalChartDrawPrimativesHelper.h
  CalChartFrame.cpp
  CalChartFrame.h
  CalChartPreferences.cpp
  CalChartPreferences.h
  CalChartSizes.cpp
  CalChartSizes.h
  CalChartSplash.cpp
  CalChartSplash.h
  CalChartToolBar.cpp
  CalChartToolBar.h
  CalChartView.cpp
  CalChartView.h
  ColorPalette.cpp
  ColorPalette.h
  ColorSetupCanvas.cpp
  ColorSetupCanvas.h
  ColorSetupDialog.cpp
  ColorSetupDialog.h
  ConfigurationDebugDialog.cpp
  ConfigurationDebugDialog.h
  ContinuityBoxDrawer.cpp
  HelpManager.cpp
  HelpManager.hpp
  HelpDialog.cpp
  HelpDialog.hpp
  ContinuityBoxDrawer.h
  ContinuityBrowser.cpp
  ContinuityBrowser.h
  ContinuityBrowserPanel.cpp
  ContinuityBrowserPanel.h
  ContinuityComposerDialog.cpp
  ContinuityComposerDialog.h
  ContinuityEditorPopup.cpp
  ContinuityEditorPopup.h
  CustomListViewPanel.cpp
  CustomListViewPanel.h
  DebugAnimationErrorsPanel.cpp
  DebugAnimationErrorsPanel.hpp
  DebugContinuityBrowser.cpp
  DebugContinuityBrowser.hpp
  DebugFieldThumbnailBrowser.cpp
  DebugFieldThumbnailBrowser.hpp
  DebugPrintContinuityEditor.cpp
  DebugPrintContinuityEditor.hpp
  EditCurveAssignments.cpp
  EditCurveAssignments.hpp
  DCSaveRestore.h
  FieldCanvas.cpp
  FieldCanvas.h
  FieldControlsToolBar.cpp
  FieldControlsToolBar.h
  FieldThumbnailBrowser.cpp
  FieldThumbnailBrowser.h
  HostAppInterface.cpp
  HostAppInterface.h
  ModeSetupDialog.cpp
  ModeSetupDialog.h
  PerformanceDialog.cpp
  PerformanceDialog.hpp
  PointPicker.cpp
  PointPicker.h
  PreferencesContCellSetup.cpp
  PreferencesContCellSetup.h
  PreferencesDrawingSetup.cpp
  PreferencesDrawingSetup.h
  PreferencesGeneralSetup.cpp
  PreferencesGeneralSetup.h
  PreferencesPrintContinuitySetup.cpp
  PreferencesPrintContinuitySetup.h
  PreferencesPrintingSetup.cpp
  PreferencesPrintingSetup.hpp
  PreferencesPSPrintingSetup.cpp
  PreferencesPSPrintingSetup.h
  PreferencesShowModeSetup.cpp
  PreferencesShowModeSetup.h
  PreferencesUtils.cpp
  PreferencesUtils.h
  PrintContinuityEditor.cpp
  PrintContinuityEditor.h
  PrintContinuityPreview.cpp
  PrintContinuityPreview.h
  PrintingPreview.cpp
  PrintingPreview.hpp
  PrintPostScriptDialog.cpp
  PrintPostScriptDialog.h
  SetupInstruments.cpp
  SetupInstruments.h
  SetupMarchers.cpp
  SetupMarchers.h
  ShowModeSetupCanvas.cpp
  ShowModeSetupCanvas.h
  ShowModeWizard.cpp
  ShowModeWizard.h
  StackDrawPlayground.cpp
  StackDrawPlayground.h
  SystemConfiguration.cpp
  SystemConfiguration.h
  TransitionSolverFrame.cpp
  TransitionSolverFrame.h
  TransitionSolverProgressFrame.cpp
  TransitionSolverProgressFrame.h
  TransitionSolverView.cpp
  TransitionSolverView.h
  WebViewDemoDialog.cpp
  WebViewDemoDialog.h
  ViewHandlers.cpp
  ViewHandlers.hpp
  ViewerPanel.cpp
  ViewerPanel.h
  ViewerPreviewDialog.cpp
  ViewerPreviewDialog.h
  ViewerServer.cpp
  ViewerServer.h
  RuntimeResources.cpp
  RuntimeResources.h
  ${VIEWER_HTML_HEADER}
  basic_ui.cpp
  basic_ui.h
  calchart.rc
  platconf.h
  ui_enums.h
  ${CalChartDocs}
  ${CalChartResources}
)

# it is important to put this before we set the resources as the CPack for Mac likes to have a minimum set of files to look good.
install(
  TARGETS CalChart
  DESTINATION .
  COMPONENT applications
)

set(AllResources ${CalChartDocs} ${CalChartResources}) 

set_target_properties(
  CalChart PROPERTIES
  RESOURCE
  "${AllResources}"
)

SetupCompilerForTarget(CalChart)

target_include_directories(
  CalChart
  PRIVATE
  "${PROJECT_SOURCE_DIR}/resources/common"
  "${CMAKE_CURRENT_BINARY_DIR}/generated"
)

# In debug builds, define the viewer source directory for live editing
if(CMAKE_BUILD_TYPE STREQUAL "Debug" AND NOT WIN32)
  target_compile_definitions(
    CalChart
    PRIVATE
    CMAKE_VIEWER_SOURCE_DIR="${PROJECT_SOURCE_DIR}/viewer"
  )
endif()

target_link_libraries(
  CalChart
  calchart_core
  nlohmann_json::nlohmann_json
  ${wxWidgets_LIBRARIES}
  wxUI
  WebP::webp
  WebP::webpdemux
)

# Add WebView2 support for static Windows builds
# The WebView2 package may be installed via nuget and its location specified
# through WEBVIEW2_LIB_PATH cmake cache variable or environment variable
if(WIN32 AND NOT BUILD_SHARED_LIBS)
  if(DEFINED ENV{WEBVIEW2_LIB_PATH} AND NOT WEBVIEW2_LIB_PATH)
    set(WEBVIEW2_LIB_PATH "$ENV{WEBVIEW2_LIB_PATH}" CACHE PATH "Path to WebView2 loader static library directory" FORCE)
  endif()

  if(WEBVIEW2_LIB_PATH)
    find_library(WEBVIEW2_LOADER_LIB
      NAMES WebView2LoaderStatic
      PATHS "${WEBVIEW2_LIB_PATH}"
      NO_DEFAULT_PATH
    )
    if(WEBVIEW2_LOADER_LIB)
      target_link_libraries(CalChart ${WEBVIEW2_LOADER_LIB})
      message(STATUS "Found WebView2LoaderStatic: ${WEBVIEW2_LOADER_LIB}")
    else()
      message(WARNING "WEBVIEW2_LIB_PATH set but WebView2LoaderStatic.lib not found in: ${WEBVIEW2_LIB_PATH}")
    endif()
  else()
    message(STATUS "WEBVIEW2_LIB_PATH not set; WebView2 may not link correctly on Windows static builds")
  endif()
endif()

# Special stuff for Mac
if(APPLE)

set_target_properties(
  CalChart PROPERTIES
  MACOSX_BUNDLE_INFO_PLIST "${PROJECT_SOURCE_DIR}/resources/macos/CalChart-Info.plist.in"
  MACOSX_BUNDLE_ICON_FILE calchart.icns
  MACOSX_BUNDLE TRUE
  MACOSX_FRAMEWORK_IDENTIFIER com.calband.CalChart
  MACOSX_BUNDLE_GUI_IDENTIFIER com.calband.CalChart
  MACOSX_BUNDLE_BUNDLE_NAME CalChart
  MACOSX_BUNDLE_BUNDLE_VERSION ${CalChart_VERSION}
  MACOSX_BUNDLE_SHORT_VERSION_STRING ${CalChart_VERSION}
  MACOSX_BUNDLE_LONG_VERSION_STRING ${CalChart_VERSION}
)

# Ensure CalChart rebuilds when help HTML is updated
if(TARGET build_help_html)
  add_dependencies(CalChart build_help_html)
  
  # Make CalChart depend on the stamp file so it knows when HTML was regenerated
  set(HELP_STAMP_FILE "${CMAKE_BINARY_DIR}/docs/.html_built")
  if(EXISTS "${HELP_STAMP_FILE}" OR TARGET build_help_html)
    add_custom_command(
      OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/help_html_copied.stamp"
      COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_BINARY_DIR}/docs/html" "$<TARGET_FILE_DIR:CalChart>/../Resources/docs/html"
      COMMAND ${CMAKE_COMMAND} -E touch "${CMAKE_CURRENT_BINARY_DIR}/help_html_copied.stamp"
      DEPENDS ${HELP_STAMP_FILE}
      COMMENT "Copying pre-built HTML help files to app bundle"
    )
    add_custom_target(copy_help_html ALL
      DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/help_html_copied.stamp"
    )
    add_dependencies(copy_help_html build_help_html CalChart)
  endif()
endif()

# Copy docs directory to the bundle's Resources
add_custom_command(
  TARGET CalChart POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
  "${PROJECT_SOURCE_DIR}/docs" "$<TARGET_FILE_DIR:CalChart>/../Resources/docs"
)

# Copy viewer assets to the bundle's Resources
# Only copy if the viewer was built (viewer/build directory exists)
if(EXISTS "${PROJECT_SOURCE_DIR}/viewer/build")
  add_custom_command(
    TARGET CalChart POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${PROJECT_SOURCE_DIR}/viewer/build" "$<TARGET_FILE_DIR:CalChart>/../Resources/viewer/build"
    COMMENT "Copying viewer assets to app bundle"
  )
endif()

# Copy viewer HTML and static assets (js/vendor, css/vendor, etc.)
add_custom_command(
  TARGET CalChart POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:CalChart>/../Resources/viewer"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${PROJECT_SOURCE_DIR}/viewer/index.html" "$<TARGET_FILE_DIR:CalChart>/../Resources/viewer/index.html"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${PROJECT_SOURCE_DIR}/viewer/js" "$<TARGET_FILE_DIR:CalChart>/../Resources/viewer/js"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${PROJECT_SOURCE_DIR}/viewer/css" "$<TARGET_FILE_DIR:CalChart>/../Resources/viewer/css"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${PROJECT_SOURCE_DIR}/viewer/img" "$<TARGET_FILE_DIR:CalChart>/../Resources/viewer/img"
  COMMENT "Copying viewer files to app bundle"
)

endif()

# special stuff for Windows
if(WIN32)

set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT "CalChart")
set_target_properties(CalChart PROPERTIES WIN32_EXECUTABLE TRUE)

if(NOT TARGET calchart_viewer_assets)
  message(FATAL_ERROR "Node.js and npm are required to embed Windows viewer resources")
endif()
file(GLOB_RECURSE WINDOWS_RESOURCE_INPUTS CONFIGURE_DEPENDS
  "${PROJECT_SOURCE_DIR}/resources/common/*"
  "${PROJECT_SOURCE_DIR}/viewer/js/*"
  "${PROJECT_SOURCE_DIR}/viewer/css/*"
  "${PROJECT_SOURCE_DIR}/viewer/img/*"
)
set(WINDOWS_RESOURCE_ARCHIVE "${CMAKE_CURRENT_BINARY_DIR}/generated/windows_resources.zip")
set(WINDOWS_RESOURCE_RC "${CMAKE_CURRENT_BINARY_DIR}/generated/windows_resources.rc")
add_custom_command(
  OUTPUT "${WINDOWS_RESOURCE_RC}" "${WINDOWS_RESOURCE_ARCHIVE}"
  COMMAND cmd /c "${NPM_EXECUTABLE}" run build
  COMMAND "${PYTHON_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/scripts/create_windows_resources.py"
    --source "${PROJECT_SOURCE_DIR}"
    --help-dir "${CMAKE_BINARY_DIR}/docs/html"
    --archive "${WINDOWS_RESOURCE_ARCHIVE}"
    --rc "${WINDOWS_RESOURCE_RC}"
  DEPENDS
    "${PROJECT_SOURCE_DIR}/scripts/create_windows_resources.py"
    "${PROJECT_SOURCE_DIR}/viewer/index.html"
    "${PROJECT_SOURCE_DIR}/viewer/Gruntfile.js"
    "${PROJECT_SOURCE_DIR}/viewer/package.json"
    "${PROJECT_SOURCE_DIR}/viewer/package-lock.json"
    "${PROJECT_SOURCE_DIR}/viewer/build/js/application.js"
    "${PROJECT_SOURCE_DIR}/viewer/build/css/app.css"
    "${CMAKE_BINARY_DIR}/docs/.html_built"
    ${WINDOWS_RESOURCE_INPUTS}
    build_help_html calchart_viewer_assets
  COMMENT "Embedding Windows application resources"
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}/viewer"
  VERBATIM
)
target_sources(CalChart PRIVATE "${WINDOWS_RESOURCE_RC}")

add_executable(WindowsResourcesTest
  tests/WindowsResourcesTest.cpp
  RuntimeResources.cpp
  HelpManager.cpp
)
SetupCompilerForTarget(WindowsResourcesTest)
target_include_directories(WindowsResourcesTest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(WindowsResourcesTest PRIVATE ${wxWidgets_LIBRARIES})
if(MINGW)
  target_link_options(WindowsResourcesTest PRIVATE -municode)
endif()
if(WEBVIEW2_LOADER_LIB)
  target_link_libraries(WindowsResourcesTest PRIVATE "${WEBVIEW2_LOADER_LIB}")
endif()
add_test(NAME WindowsRelocatedResources
  COMMAND "${PYTHON_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/scripts/test_windows_relocation.py"
    "$<TARGET_FILE:CalChart>" "$<TARGET_FILE:WindowsResourcesTest>")
set_tests_properties(WindowsRelocatedResources PROPERTIES TIMEOUT 180)

add_custom_command(
  TARGET CalChart POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
  "${PROJECT_SOURCE_DIR}/resources" $<TARGET_FILE_DIR:CalChart>/resources
)

add_custom_command(
  TARGET CalChart POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
  "${PROJECT_SOURCE_DIR}/docs" $<TARGET_FILE_DIR:CalChart>/docs
)

# Copy generated HTML docs
add_dependencies(CalChart build_help_html)
add_custom_command(
  TARGET CalChart POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_BINARY_DIR}/docs/html" "$<TARGET_FILE_DIR:CalChart>/docs/html"
)
add_custom_target(copy_help_html ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_BINARY_DIR}/docs/html" "$<TARGET_FILE_DIR:CalChart>/docs/html"
  DEPENDS build_help_html CalChart
)

# Copy viewer assets (Windows)
if(EXISTS "${PROJECT_SOURCE_DIR}/viewer/build")
  add_custom_command(
    TARGET CalChart POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${PROJECT_SOURCE_DIR}/viewer/build" "$<TARGET_FILE_DIR:CalChart>/viewer/build"
    COMMENT "Copying viewer assets (Windows)"
  )
endif()
add_custom_command(
  TARGET CalChart POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:CalChart>/viewer"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${PROJECT_SOURCE_DIR}/viewer/index.html" "$<TARGET_FILE_DIR:CalChart>/viewer/index.html"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${PROJECT_SOURCE_DIR}/viewer/js" "$<TARGET_FILE_DIR:CalChart>/viewer/js"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${PROJECT_SOURCE_DIR}/viewer/css" "$<TARGET_FILE_DIR:CalChart>/viewer/css"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${PROJECT_SOURCE_DIR}/viewer/img" "$<TARGET_FILE_DIR:CalChart>/viewer/img"
  COMMENT "Copying viewer files (Windows)"
)

target_sources(CalChart PRIVATE ${PROJECT_SOURCE_DIR}/resources/windows/WindowsHiDPI.manifest)

endif ()

# Copy docs for Linux/Unix (non-Windows, non-Apple)
if(NOT WIN32 AND NOT APPLE)
add_custom_command(
  TARGET CalChart POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
  "${PROJECT_SOURCE_DIR}/docs" "$<TARGET_FILE_DIR:CalChart>/docs"
)

# Copy generated HTML docs
add_dependencies(CalChart build_help_html)
add_custom_command(
  TARGET CalChart POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_BINARY_DIR}/docs/html" "$<TARGET_FILE_DIR:CalChart>/docs/html"
)
add_custom_target(copy_help_html ALL
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_BINARY_DIR}/docs/html" "$<TARGET_FILE_DIR:CalChart>/docs/html"
  DEPENDS build_help_html CalChart
)

# Copy viewer assets (Linux)
if(EXISTS "${PROJECT_SOURCE_DIR}/viewer/build")
  add_custom_command(
    TARGET CalChart POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${PROJECT_SOURCE_DIR}/viewer/build" "$<TARGET_FILE_DIR:CalChart>/viewer/build"
    COMMENT "Copying viewer assets (Linux)"
  )
endif()
add_custom_command(
  TARGET CalChart POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:CalChart>/viewer"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${PROJECT_SOURCE_DIR}/viewer/index.html" "$<TARGET_FILE_DIR:CalChart>/viewer/index.html"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${PROJECT_SOURCE_DIR}/viewer/js" "$<TARGET_FILE_DIR:CalChart>/viewer/js"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${PROJECT_SOURCE_DIR}/viewer/css" "$<TARGET_FILE_DIR:CalChart>/viewer/css"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${PROJECT_SOURCE_DIR}/viewer/img" "$<TARGET_FILE_DIR:CalChart>/viewer/img"
  COMMENT "Copying viewer files (Linux)"
)
endif()

# we add some targets for docs and images so we can pack them for windows
# see http://yanivresearch.info/software/CPackWindowsTutorial/CPackForWindows.html
## Install top-level doc files and the docs/source directory (if present)
if(CalChartDocFiles)
  install(
    FILES
      ${CalChartDocFiles}
    DESTINATION docs
    COMPONENT Docs
  )
endif()

# Install any subdirectories found under docs/ (e.g. docs/source)
foreach(_docdir ${CalChartDocDirs})
  get_filename_component(_basename ${_docdir} NAME)
  install(
    DIRECTORY "${_docdir}/"
    DESTINATION docs/${_basename}
    COMPONENT Docs
  )
endforeach()

install(
  FILES ${CalChartResources}
  DESTINATION resources
  COMPONENT Resources
)

if(NOT MSVC)
  add_subdirectory(tests)
endif()
