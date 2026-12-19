cmake_minimum_required(VERSION 3.24)
project(OmniFileOcean VERSION 1.0.0 LANGUAGES CXX)

set(HUXERUI_HOME "$ENV{HUXERUI_HOME}" CACHE PATH "Matching HuxerUI SDK")
set(FREEIDE_PLUGIN_SDK "" CACHE PATH "OmniFile plugin SDK for the selected configuration")
find_package(HuxerUI CONFIG REQUIRED COMPONENTS shared HINTS "${HUXERUI_HOME}")
include("${FREEIDE_PLUGIN_SDK}/PluginKit.cmake")
add_library(ocean MODULE ocean.cpp)
hpk_add_plugin(ocean MANIFEST plugin.json.in)
file(READ "${FREEIDE_PLUGIN_SDK}/cpp-abi.txt" abi)
target_compile_definitions(ocean PRIVATE "FREEIDE_EXPECTED_PLUGIN_ABI=\"${abi}\"")
get_target_property(package_directory ocean HPK_PACKAGE_DIRECTORY)
add_custom_command(TARGET ocean-package POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${FREEIDE_PLUGIN_SDK}/LICENSE-Lib-PluginKit.txt"
        "${package_directory}/LICENSE-Lib-PluginKit.txt"
    VERBATIM)
