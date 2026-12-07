cmake_minimum_required(VERSION 3.20)
project(ObjectLabel LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(ObjectLabel SHARED
    src/main.cpp
    src/shv.cpp
    src/log.cpp
    src/config.cpp
    src/names.cpp
    src/draw.cpp
    src/script.cpp
)

target_include_directories(ObjectLabel PRIVATE src)

if(MSVC)
    target_compile_options(ObjectLabel PRIVATE /W4 /EHsc /utf-8)
    target_compile_definitions(ObjectLabel PRIVATE _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
    set_property(TARGET ObjectLabel PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

set_target_properties(ObjectLabel PROPERTIES
    SUFFIX ".asi"
    OUTPUT_NAME "ObjectLabel"
)

add_custom_command(TARGET ObjectLabel POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/ObjectLabel.ini"
        "$<TARGET_FILE_DIR:ObjectLabel>/ObjectLabel.ini"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/ObjectLabel.models.txt"
        "$<TARGET_FILE_DIR:ObjectLabel>/ObjectLabel.models.txt"
)
