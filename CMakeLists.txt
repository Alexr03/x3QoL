cmake_minimum_required(VERSION 3.24)
project(x3qol VERSION 0.1.0 LANGUAGES CXX) # the release workflow checks a release branch against this

add_library(x3qol SHARED src/x3qol.cpp src/features.cpp src/menu.cpp)
target_include_directories(x3qol PRIVATE vendor)
target_compile_features(x3qol PRIVATE cxx_std_20)
target_compile_options(x3qol PRIVATE /W4 /permissive- /utf-8)
target_compile_definitions(x3qol PRIVATE _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE X3QOL_VERSION="${PROJECT_VERSION}")
target_link_libraries(x3qol PRIVATE psapi user32 gdi32)
# Static runtime: the DLL is dropped into larp's mods folder on its own.
set_target_properties(x3qol PROPERTIES PREFIX "" OUTPUT_NAME "x3QoL" SUFFIX ".dll"
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
