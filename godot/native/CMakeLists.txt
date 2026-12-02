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

set(pickup_manifest "${CMAKE_CURRENT_SOURCE_DIR}/../assets/pickups.json")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${pickup_manifest}")
file(READ "${pickup_manifest}" pickup_json)
string(JSON pickup_count LENGTH "${pickup_json}" pickups)
string(JSON pickup_total_weight GET "${pickup_json}" totalSpawnWeight)
if(pickup_count LESS 1 OR NOT pickup_total_weight MATCHES "^[1-9][0-9]*$")
    message(FATAL_ERROR "A pickup catalog must have entries and a positive total spawn weight")
endif()
math(EXPR last_pickup "${pickup_count} - 1")
set(pickup_rows "")
set(weight_sum 0)
foreach(index RANGE ${last_pickup})
    foreach(field frame growth score spawnWeight)
        string(JSON ${field} GET "${pickup_json}" pickups ${index} ${field})
    endforeach()
    if(NOT frame MATCHES "^[a-z][a-z0-9_-]*$" OR NOT growth MATCHES "^[1-9][0-9]*$"
       OR NOT score MATCHES "^[1-9][0-9]*$" OR NOT spawnWeight MATCHES "^[1-9][0-9]*$")
        message(FATAL_ERROR "Invalid pickup entry ${index} in ${pickup_manifest}")
    endif()
    math(EXPR weight_sum "${weight_sum} + ${spawnWeight}")
    string(APPEND pickup_rows "    {\"${frame}\", ${growth}, ${score}, ${spawnWeight}},\n")
endforeach()
if(NOT weight_sum EQUAL pickup_total_weight)
    message(FATAL_ERROR "Pickup spawn weights do not match totalSpawnWeight")
endif()
configure_file(pickup_catalog.hpp.in pickup_catalog.hpp @ONLY)

find_package(PkgConfig REQUIRED)
pkg_check_modules(SNAKE_CORE REQUIRED plainroot-core)

add_library(plainroot_snake_godot SHARED snake_extension.cpp snake_scores.cpp ../../src/snake_model.cpp)
target_include_directories(plainroot_snake_godot PRIVATE ../../src "${CMAKE_CURRENT_BINARY_DIR}")
foreach(include_dir IN LISTS SNAKE_CORE_INCLUDE_DIRS)
    if(IS_DIRECTORY "${include_dir}")
        target_include_directories(plainroot_snake_godot SYSTEM PRIVATE "${include_dir}")
    endif()
endforeach()
target_compile_features(plainroot_snake_godot PRIVATE cxx_std_23)
target_link_libraries(plainroot_snake_godot PRIVATE godot::cpp ${SNAKE_CORE_LINK_LIBRARIES})
set_target_properties(plainroot_snake_godot PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
    BUILD_RPATH_USE_ORIGIN ON
    INSTALL_RPATH "$ORIGIN"
)
install(TARGETS plainroot_snake_godot LIBRARY DESTINATION bin)
