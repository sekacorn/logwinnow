# SPDX-FileCopyrightText: 2026 Sekacorn
# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.16)
project(logwinnow VERSION 0.3.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(LOGWINNOW_SANITIZE "Enable AddressSanitizer and, outside MSVC, UBSan" OFF)

if(MSVC)
    add_compile_options(/W4 /WX /permissive- /utf-8)
    if(LOGWINNOW_SANITIZE)
        add_compile_options(/fsanitize=address /Zi)
        add_link_options(/INCREMENTAL:NO /DEBUG)
    endif()
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
    if(LOGWINNOW_SANITIZE)
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

add_library(logwinnow_core src/masker.cpp
    src/json_line.cpp
    src/reader.cpp
    src/miner.cpp
    src/comparator.cpp
    src/reporters.cpp)
target_include_directories(logwinnow_core PUBLIC src)
target_include_directories(logwinnow_core SYSTEM PRIVATE third_party)

add_executable(logwinnow src/cli.cpp)
if(MSVC)
    target_sources(logwinnow PRIVATE src/logwinnow.manifest)
endif()
target_compile_definitions(logwinnow PRIVATE LOGWINNOW_VERSION="${PROJECT_VERSION}")
target_link_libraries(logwinnow PRIVATE logwinnow_core)
install(TARGETS logwinnow RUNTIME DESTINATION bin)

include(CTest)
if(BUILD_TESTING)
    foreach(module masker reader miner comparator reporters json_line)
        add_executable(test_${module} tests/${module}.cpp)
        target_link_libraries(test_${module} PRIVATE logwinnow_core)
        add_test(NAME ${module} COMMAND test_${module})
    endforeach()
    add_test(NAME cli COMMAND ${CMAKE_COMMAND} "-DPROGRAM=$<TARGET_FILE:logwinnow>"
             "-DEXPECTED_VERSION=${PROJECT_VERSION}" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli.cmake")
endif()
