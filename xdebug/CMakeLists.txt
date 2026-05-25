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

add_library(xdebug SHARED
    src/Command.cpp
    src/CommandParser.cpp
    src/DebugServer.cpp
)

target_include_directories(xdebug
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(xdebug PUBLIC Threads::Threads)

set_target_properties(xdebug PROPERTIES
    OUTPUT_NAME xdebug
    SUFFIX ".so"
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/xdebug
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/xdebug
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/xdebug
)
