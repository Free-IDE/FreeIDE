cmake_minimum_required(VERSION 3.24)
project(FreeIDEHtmlPreview VERSION 0.1.0 LANGUAGES CXX)

set(HUXERUI_HOME "$ENV{HUXERUI_HOME}" CACHE PATH "Matching HuxerUI SDK")
set(FREEIDE_PLUGIN_SDK "$ENV{FREEIDE_PLUGIN_SDK}" CACHE PATH "FreeIDE desktop SDK export")
find_package(HuxerUI CONFIG REQUIRED COMPONENTS shared HINTS "${HUXERUI_HOME}")
find_package(LibXml2 REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GLIB REQUIRED IMPORTED_TARGET glib-2.0)
include("${FREEIDE_PLUGIN_SDK}/PluginKit.cmake")

add_library(html_page STATIC page.cpp)
target_compile_features(html_page PUBLIC cxx_std_20)
target_link_libraries(html_page PRIVATE LibXml2::LibXml2 PkgConfig::GLIB)
set_target_properties(html_page PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_library(freeide-html-preview MODULE plugin.cpp preview.cpp)
target_link_libraries(freeide-html-preview PRIVATE html_page)
hpk_add_plugin(freeide-html-preview MANIFEST plugin.json.in)
set_target_properties(freeide-html-preview PROPERTIES SKIP_BUILD_RPATH ON)
file(STRINGS "${FREEIDE_PLUGIN_SDK}/cpp-abi.txt" abi LIMIT_COUNT 1)
target_compile_definitions(freeide-html-preview PRIVATE "FREEIDE_EXPECTED_PLUGIN_ABI=\"${abi}\"")
get_target_property(package_directory freeide-html-preview HPK_PACKAGE_DIRECTORY)
add_custom_target(html-notices
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${package_directory}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${FREEIDE_PLUGIN_SDK}/LICENSE-Lib-PluginKit.txt" "${package_directory}"
    VERBATIM)
add_dependencies(freeide-html-preview-package html-notices)

include(CTest)
if (BUILD_TESTING)
    add_executable(html_page_tests tests.cpp)
    target_compile_features(html_page_tests PRIVATE cxx_std_23)
    target_link_libraries(html_page_tests PRIVATE html_page)
    add_test(NAME html.page COMMAND html_page_tests)
endif ()
