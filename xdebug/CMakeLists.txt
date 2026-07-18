# Copyright (C) 2026  kgbook
#
# This library is free software; you can redistribute it and/or
# modify it under the terms of the GNU Lesser General Public
# License as published by the Free Software Foundation; either
# version 2.1 of the License, or (at your option) any later version.
#
# This library is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
# Lesser General Public License for more details.

cmake_minimum_required(VERSION 3.16)

project(xdebug VERSION 0.1.0 LANGUAGES CXX)

find_package(Threads REQUIRED)

option(XDEBUG_BUILD_SHARED "Build the xdebug shared library" ON)
option(XDEBUG_BUILD_STATIC "Build the xdebug static library" ON)

set(XDEBUG_SOURCES
    src/Command.cpp
    src/CommandParser.cpp
    src/DebugServer.cpp
)

function(xdebug_configure_target target)
    target_include_directories(${target}
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/include
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src
    )

    target_link_libraries(${target} PUBLIC Threads::Threads)
    if(WIN32)
        target_link_libraries(${target} PUBLIC ws2_32)
        target_compile_definitions(${target} PRIVATE
            WIN32_LEAN_AND_MEAN
            _WIN32_WINNT=0x0602)
        set_target_properties(${target} PROPERTIES
            WINDOWS_EXPORT_ALL_SYMBOLS ON)
    endif()

    set_target_properties(${target} PROPERTIES
        OUTPUT_NAME xdebug
        LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/xdebug
        ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/xdebug
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/xdebug
    )
endfunction()

if(XDEBUG_BUILD_SHARED)
    add_library(xdebug SHARED ${XDEBUG_SOURCES})
    xdebug_configure_target(xdebug)
endif()

if(XDEBUG_BUILD_STATIC)
    add_library(xdebug_static STATIC ${XDEBUG_SOURCES})
    set_target_properties(xdebug_static PROPERTIES POSITION_INDEPENDENT_CODE ON)
    xdebug_configure_target(xdebug_static)
endif()
