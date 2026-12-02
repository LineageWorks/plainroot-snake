cmake_minimum_required(VERSION 3.21)
project(plainroot_snake_godot LANGUAGES CXX)

set(GODOT_CPP_DIR "" CACHE PATH "Pinned godot-cpp source checkout")
set(GODOTCPP_DEFAULT_API_VERSION "4.8")
set(GODOTCPP_BUILD_PROFILE "${CMAKE_CURRENT_SOURCE_DIR}/build-profile.json")
add_subdirectory("${GODOT_CPP_DIR}" godot-cpp EXCLUDE_FROM_ALL)

set(PLAINROOT_GODOT_DIR "" CACHE PATH "Plainroot shared Godot extensions")
if(PLAINROOT_GODOT_DIR)
    add_subdirectory("${PLAINROOT_GODOT_DIR}" plainroot-godot)
endif()

add_library(plainroot_snake_godot SHARED snake_extension.cpp ../../src/snake_model.cpp)
target_include_directories(plainroot_snake_godot PRIVATE ../../src)
target_compile_features(plainroot_snake_godot PRIVATE cxx_std_23)
target_link_libraries(plainroot_snake_godot PRIVATE godot::cpp)
set_target_properties(plainroot_snake_godot PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
    BUILD_RPATH_USE_ORIGIN ON
    INSTALL_RPATH "$ORIGIN"
)
install(TARGETS plainroot_snake_godot LIBRARY DESTINATION bin)
