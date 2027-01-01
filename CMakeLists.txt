cmake_minimum_required(VERSION 3.21)

project(ace-renderer VERSION 0.0.1 LANGUAGES CXX)

set(EXE_NAME main)

set(CMAKE_CXX_STANDARD 23)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_definitions(TOML_EXCEPTIONS=0)

set(SOURCE_FILES
    src/main.cpp
    src/core/base_application.hpp
    src/core/config_parser.hpp
    src/core/engine.cpp
    src/core/engine.hpp
    src/app/application.cpp
    src/app/application.hpp
    src/app/config_policy.cpp
    src/app/config_policy.hpp
    src/app/config.hpp
    src/app/drawable_window.cpp
    src/app/drawable_window.hpp
    src/app/model.cpp
    src/app/model.hpp
    src/app/obj_loader.cpp
    src/app/obj_loader.hpp
    src/app/timer.hpp
    src/app/texture_renderer.cpp
    src/app/texture_renderer.hpp
    src/app/texture.cpp
    src/app/texture.hpp
    src/platform/sdl_application.cpp
    src/platform/sdl_application.hpp
)

include(cmake/imgui.cmake)
include(cmake/imgui_club.cmake)

add_subdirectory(external/SDL EXCLUDE_FROM_ALL SYSTEM)
add_subdirectory(external/spdlog EXCLUDE_FROM_ALL SYSTEM)
add_subdirectory(external/argparse EXCLUDE_FROM_ALL SYSTEM)
add_subdirectory(external/magic_enum EXCLUDE_FROM_ALL SYSTEM)
add_subdirectory(external/tomlplusplus EXCLUDE_FROM_ALL SYSTEM)
add_subdirectory(external/onetbb EXCLUDE_FROM_ALL SYSTEM)
add_subdirectory(external/blend2d EXCLUDE_FROM_ALL SYSTEM)

add_executable(${EXE_NAME} ${SOURCE_FILES})

target_include_directories(${EXE_NAME} PRIVATE "${CMAKE_SOURCE_DIR}/src")

target_link_libraries(${EXE_NAME} PRIVATE SDL3::SDL3)
target_link_libraries(${EXE_NAME} PRIVATE spdlog::spdlog)
target_link_libraries(${EXE_NAME} PRIVATE argparse::argparse)
target_link_libraries(${EXE_NAME} PRIVATE magic_enum::magic_enum)
target_link_libraries(${EXE_NAME} PRIVATE tomlplusplus::tomlplusplus)
target_link_libraries(${EXE_NAME} PRIVATE imgui::imgui)
target_link_libraries(${EXE_NAME} PRIVATE TBB::tbb)
target_link_libraries(${EXE_NAME} PRIVATE blend2d::blend2d)
