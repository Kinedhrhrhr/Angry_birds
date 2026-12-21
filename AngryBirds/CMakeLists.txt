cmake_minimum_required(VERSION 3.21)
project(AngryBirds LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SFML 3 CONFIG REQUIRED COMPONENTS System Window Graphics Audio)
find_package(box2d CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

add_executable(AngryBirds
    AngryBirds.cpp
    Game.cpp
    Birds.cpp
    Render.cpp
    Ui.cpp
    Levels.cpp
    Level.cpp
    Physics.cpp
    Resources.cpp
    Save.cpp
)

target_link_libraries(AngryBirds PRIVATE
    SFML::Graphics
    SFML::Audio
    SFML::Window
    SFML::System
    box2d::box2d
    nlohmann_json::nlohmann_json
)

if(MSVC)
    target_compile_options(AngryBirds PRIVATE /utf-8)
endif()

set_target_properties(AngryBirds PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:AngryBirds>"
)

add_custom_command(TARGET AngryBirds POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:AngryBirds>/assets
)
