# Patter: CLAP, VST3 and AU (macOS) / CLAP and VST3 (Windows, Linux), built with clap-wrapper (Gullay's shell).
#
# macOS:   sh build-all-mac.sh    (needs CMake: brew install cmake; the first build downloads the SDKs)
# Windows: built by GitHub Actions (.github/workflows/build.yml); by hand:
#          cmake -B build -A x64 -T ClangCL -DWEBVIEW2_DIR=<unpacked Microsoft.Web.WebView2 NuGet package>
# Linux:   cmake -B build-cmake && cmake --build build-cmake    (CLAP and VST3, no window)
# Options: -DPT_SMOOTH_LANES=<n> sets how many Smooth (Signalsmith) lanes there are (default 4).
cmake_minimum_required(VERSION 3.21)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Oldest macOS")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "" FORCE)
project(Patter VERSION 0.4.9 LANGUAGES C CXX)
if(APPLE)
  enable_language(OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()
set(PT_SMOOTH_LANES 4 CACHE STRING "Smooth (Signalsmith Stretch) lanes")

include(FetchContent)
set(CLAP_WRAPPER_OUTPUT_NAME clap-wrapper-target)
set(CLAP_WRAPPER_DONT_ADD_TARGETS TRUE)
set(CLAP_WRAPPER_DOWNLOAD_DEPENDENCIES TRUE)
FetchContent_Declare(clap GIT_REPOSITORY https://github.com/free-audio/clap.git GIT_TAG 1.2.7 GIT_SHALLOW ON)
FetchContent_Declare(clap-wrapper GIT_REPOSITORY https://github.com/free-audio/clap-wrapper.git
                     GIT_TAG 2a4da4db3665ca18dd0830c5dec4303d3765efec)
FetchContent_MakeAvailable(clap clap-wrapper)

# the window page, embedded as a header
find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
  execute_process(COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/embed_gui.py
                  WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
endif()

add_library(patter-impl STATIC src/pt_clap.cpp)
target_include_directories(patter-impl PUBLIC src)
target_include_directories(patter-impl SYSTEM PUBLIC libs/signalsmith-stretch/include libs/signalsmith-linear/include libs/sst-filters-include libs/sst-basic-blocks-include libs/simde)
target_link_libraries(patter-impl PUBLIC clap)
target_compile_definitions(patter-impl PUBLIC PT_SEPARATE_ENTRY=1 PT_SMOOTH_LANES=${PT_SMOOTH_LANES})
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  target_compile_options(patter-impl PRIVATE -Wall -Wextra)
endif()

if(APPLE)
  string(TIMESTAMP PT_BUILD_TAG "%s")
  target_sources(patter-impl PRIVATE src/pt_gui_mac.mm)
  set_source_files_properties(src/pt_gui_mac.mm PROPERTIES COMPILE_FLAGS "-fno-objc-arc -DPT_OBJC_SUFFIX=${PT_BUILD_TAG}")
  target_link_libraries(patter-impl PUBLIC "-framework Cocoa" "-framework WebKit")
  set(PT_FORMATS CLAP VST3 AUV2)
elseif(WIN32)
  set(WEBVIEW2_DIR "" CACHE PATH "Unpacked Microsoft.Web.WebView2 NuGet package")
  if(NOT WEBVIEW2_DIR)
    message(FATAL_ERROR "Set WEBVIEW2_DIR to the unpacked Microsoft.Web.WebView2 NuGet package")
  endif()
  target_sources(patter-impl PRIVATE src/pt_gui_win.cpp)
  target_include_directories(patter-impl PRIVATE ${WEBVIEW2_DIR}/build/native/include)
  target_link_libraries(patter-impl PUBLIC ${WEBVIEW2_DIR}/build/native/x64/WebView2LoaderStatic.lib version shlwapi ole32 shell32 uuid)
  target_compile_definitions(patter-impl PUBLIC _USE_MATH_DEFINES NOMINMAX _CRT_SECURE_NO_WARNINGS)
  set(PT_FORMATS CLAP VST3)
else()
  target_compile_definitions(patter-impl PUBLIC PT_NO_WINDOW)
  set(PT_FORMATS CLAP VST3)
endif()

make_clapfirst_plugins(
  TARGET_NAME patter
  IMPL_TARGET patter-impl
  OUTPUT_NAME "Patter"
  ENTRY_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/src/pt_entry.cpp"
  BUNDLE_IDENTIFIER "com.otiskanno.patter"
  BUNDLE_VERSION ${PROJECT_VERSION}
  WINDOWS_FOLDER_VST3 TRUE
  PLUGIN_FORMATS ${PT_FORMATS}
  COPY_AFTER_BUILD FALSE
  AUV2_MANUFACTURER_NAME "Otis Kanno"
  AUV2_MANUFACTURER_CODE "OtKa"
  AUV2_SUBTYPE_CODE "Patr"
  AUV2_INSTRUMENT_TYPE "aumf" # a music effect: it takes MIDI (recording, Keys Transpose, Learn)
)

# the tests as programs, for CI: cmake -DPT_TESTS=ON
option(PT_TESTS "Build the test programs" OFF)
if(PT_TESTS)
  add_executable(pt_engine_tests tests/pt_engine_tests.cpp)
  target_include_directories(pt_engine_tests PRIVATE src)
  target_include_directories(pt_engine_tests SYSTEM PRIVATE libs/signalsmith-stretch/include libs/signalsmith-linear/include libs/sst-filters-include libs/sst-basic-blocks-include libs/simde)
  add_executable(pt_host_test tests/pt_host_test.cpp)
  target_include_directories(pt_host_test PRIVATE libs/clap-main/include)
  # v0.4.9: the strict host test, and the same-sound comparison of two builds
  add_executable(v049_strict tools/tests-extra/v049_strict.cpp)
  add_executable(v049_same_sound tools/tests-extra/v049_same_sound.cpp)
  foreach(t v049_strict v049_same_sound)
    target_include_directories(${t} PRIVATE libs/clap-main/include)
  endforeach()
  if(UNIX)
    target_link_libraries(pt_host_test PRIVATE dl)
    find_package(Threads REQUIRED)
    target_link_libraries(v049_strict PRIVATE dl Threads::Threads)
    target_link_libraries(v049_same_sound PRIVATE dl)
  endif()
endif()
