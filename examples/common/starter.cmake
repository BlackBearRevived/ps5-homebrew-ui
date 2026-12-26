# ps5-homebrew-ui - Build a desktop app against an installed kit.
# Copyright (C) 2026 BlackBearReloaded
# SPDX-License-Identifier: GPL-3.0-or-later

find_package(PS5HomebrewUI CONFIG REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(X11 REQUIRED IMPORTED_TARGET x11)
find_package(OpenGL REQUIRED COMPONENTS OpenGL GLX)
add_executable(${PROJECT_NAME} main.cpp)
target_compile_definitions(${PROJECT_NAME} PRIVATE GL_GLEXT_PROTOTYPES=1 HUI_ASSETS="${PS5HomebrewUI_ASSET_DIR}")
target_link_libraries(${PROJECT_NAME} PRIVATE hui::ui PkgConfig::X11 OpenGL::GLX)
enable_testing()
add_test(NAME interactive_flow COMMAND ${PROJECT_NAME})
set_tests_properties(interactive_flow PROPERTIES ENVIRONMENT "HUI_STARTER_SMOKE=1" TIMEOUT 45)
