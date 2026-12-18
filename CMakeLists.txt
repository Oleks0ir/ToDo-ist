cmake_minimum_required(VERSION 3.23)

project(todoist)

include(FetchContent)
if(EXISTS ${CMAKE_SOURCE_DIR}/lib/json/CMakeLists.txt)
    set(FETCHCONTENT_SOURCE_DIR_NLOHMANN_JSON ${CMAKE_SOURCE_DIR}/lib/json)
endif()
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

add_executable(todoist)

target_sources(
    todoist
    PRIVATE
    main.cpp
    lib/functions.cpp
    lib/yapping.cpp
)

target_link_libraries(todoist PRIVATE nlohmann_json::nlohmann_json)