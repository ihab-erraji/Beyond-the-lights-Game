cmake_minimum_required(VERSION 3.28)
project(BelowTheLight LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# SFML 3.1.0 is downloaded and built automatically the first time.
include(FetchContent)
set(SFML_BUILD_AUDIO ON)
set(SFML_BUILD_NETWORK OFF)
set(BUILD_SHARED_LIBS OFF)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.1.0
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(SFML)

# source files contain French and Arabic text, saved as UTF-8
if(MSVC)
    add_compile_options(/utf-8)
endif()

add_executable(BelowTheLight
    src/main.cpp src/Game.cpp src/Menu.cpp src/Level.cpp src/Player.cpp
    src/Animation.cpp src/Controls.cpp src/Sounds.cpp src/Localization.cpp src/Particles.cpp src/World.cpp src/Quiz.cpp src/Ui.cpp)
target_link_libraries(BelowTheLight PRIVATE SFML::Graphics SFML::Audio)

# copy "assets" next to the .exe on EVERY build (even when only pictures / fonts changed and no C++ file did)
add_custom_target(copy_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:BelowTheLight>/assets)
add_dependencies(BelowTheLight copy_assets)

# headless level test (no window needed)
add_executable(solve_levels EXCLUDE_FROM_ALL tests/solve.cpp src/World.cpp)
target_include_directories(solve_levels PRIVATE src)
