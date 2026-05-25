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

project(xdebug_demo VERSION 0.1.0 LANGUAGES CXX)

add_executable(xdebug_demo
    main.cpp
)

target_link_libraries(xdebug_demo PRIVATE xdebug)

set_target_properties(xdebug_demo PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/demo
    BUILD_RPATH "${CMAKE_BINARY_DIR}/xdebug"
)
