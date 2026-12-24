cmake_minimum_required(VERSION 3.20)
project(ObjectLabel LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Name lookup, settings, and the log do not call the game. The host test
# program links only this library. The .asi links it as well.
add_library(objectlabel_core STATIC
    src/log.cpp
    src/config.cpp
    src/names.cpp
    src/dict.cpp
    src/fav.cpp
    src/ignore.cpp
    src/highlight.cpp
    src/review.cpp
    src/speechmatch.cpp
)
target_include_directories(objectlabel_core PUBLIC src)
set_target_properties(objectlabel_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    target_compile_options(objectlabel_core PRIVATE /W4 /EHsc /utf-8)
    target_compile_definitions(objectlabel_core PRIVATE _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
    set_property(TARGET objectlabel_core PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
else()
    target_compile_options(objectlabel_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    add_library(ObjectLabel SHARED
        src/main.cpp
        src/shv.cpp
        src/draw.cpp
        src/script.cpp
        src/gloss.cpp
        src/garage.cpp
        src/reload.cpp
        src/practice.cpp
        src/listen.cpp
        src/asr.cpp
    )
    target_link_libraries(ObjectLabel PRIVATE objectlabel_core ole32 uuid user32 gdi32 sapi ws2_32)
    if(MSVC)
        target_compile_options(ObjectLabel PRIVATE /W4 /EHsc /utf-8)
        target_compile_definitions(ObjectLabel PRIVATE _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
        set_property(TARGET ObjectLabel PROPERTY
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    elseif(MINGW)
        target_link_options(ObjectLabel PRIVATE -static-libgcc -static-libstdc++ -Wl,-Bstatic -lstdc++ -lpthread -Wl,-Bdynamic)
    endif()
    set_target_properties(ObjectLabel PROPERTIES
        PREFIX ""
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
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/ObjectLabel.dict.txt"
            "$<TARGET_FILE_DIR:ObjectLabel>/ObjectLabel.dict.txt"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/ObjectLabel.items.txt"
            "$<TARGET_FILE_DIR:ObjectLabel>/ObjectLabel.items.txt"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/ObjectLabel.levels.txt"
            "$<TARGET_FILE_DIR:ObjectLabel>/ObjectLabel.levels.txt"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/ObjectLabel.hash.txt"
            "$<TARGET_FILE_DIR:ObjectLabel>/ObjectLabel.hash.txt"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/ObjectLabel.places.txt"
            "$<TARGET_FILE_DIR:ObjectLabel>/ObjectLabel.places.txt"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/ObjectLabel.ignore.txt"
            "$<TARGET_FILE_DIR:ObjectLabel>/ObjectLabel.ignore.txt"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/ObjectLabel.highlight.txt"
            "$<TARGET_FILE_DIR:ObjectLabel>/ObjectLabel.highlight.txt"
    )
    if(EXISTS "${CMAKE_SOURCE_DIR}/ObjectLabel.asr.txt")
        add_custom_command(TARGET ObjectLabel POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_SOURCE_DIR}/ObjectLabel.asr.txt"
                "$<TARGET_FILE_DIR:ObjectLabel>/ObjectLabel.asr.txt"
        )
    endif()
endif()

if(NOT CMAKE_CROSSCOMPILING)
    enable_testing()
    add_executable(objectlabel_tests tests/test_core.cpp)
    target_link_libraries(objectlabel_tests PRIVATE objectlabel_core)
    if(MSVC)
        target_compile_options(objectlabel_tests PRIVATE /W4 /EHsc /utf-8)
        target_compile_definitions(objectlabel_tests PRIVATE _CRT_SECURE_NO_WARNINGS UNICODE _UNICODE)
        set_property(TARGET objectlabel_tests PROPERTY
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    else()
        target_compile_options(objectlabel_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME core COMMAND objectlabel_tests)
endif()
