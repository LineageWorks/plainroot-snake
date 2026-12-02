cmake_minimum_required(VERSION 3.21)
project(plainroot_snake_godot LANGUAGES CXX)

set(GODOT_CPP_DIR "" CACHE PATH "Pinned godot-cpp source checkout")
set(GODOTCPP_DEFAULT_API_VERSION "4.8")
set(GODOTCPP_BUILD_PROFILE "${CMAKE_CURRENT_SOURCE_DIR}/build-profile.json")
add_subdirectory("${GODOT_CPP_DIR}" godot-cpp EXCLUDE_FROM_ALL)

find_package(PkgConfig REQUIRED)
pkg_check_modules(PLAINROOT_PREFERENCES REQUIRED plainroot-config plainroot-core)

add_library(plainroot_snake_godot SHARED
    snake_extension.cpp
    ../../src/preferences.cpp
    ../../src/snake_model.cpp
)
target_include_directories(plainroot_snake_godot PRIVATE ../../src)
target_compile_features(plainroot_snake_godot PRIVATE cxx_std_23)
# Meson's uninstalled metadata can list mirrored include directories that a
# project does not generate. The adjacent source include directories are present.
foreach(include_dir IN LISTS PLAINROOT_PREFERENCES_INCLUDE_DIRS)
    if(IS_DIRECTORY "${include_dir}")
        target_include_directories(plainroot_snake_godot SYSTEM PRIVATE "${include_dir}")
    endif()
endforeach()
target_compile_options(plainroot_snake_godot PRIVATE ${PLAINROOT_PREFERENCES_CFLAGS_OTHER})
target_link_libraries(plainroot_snake_godot PRIVATE godot::cpp ${PLAINROOT_PREFERENCES_LINK_LIBRARIES})
target_link_options(plainroot_snake_godot PRIVATE ${PLAINROOT_PREFERENCES_LDFLAGS_OTHER})
set_target_properties(plainroot_snake_godot PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
    BUILD_RPATH_USE_ORIGIN ON
    INSTALL_RPATH "$ORIGIN"
)
install(TARGETS plainroot_snake_godot LIBRARY DESTINATION bin)
